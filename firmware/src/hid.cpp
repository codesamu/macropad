// hid.cpp - HID over GATT on top of NimBLE-Arduino 2.x.
//
// Report 1: boot-style keyboard (modifiers + 6 key slots)
// Report 2: one 16-bit consumer usage (volume, media, brightness)
#include "hid.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <NimBLEServer.h>

#include "hid_keys.h"

namespace {

// ------------------------------------------------------- report descriptor ---
uint8_t REPORT_MAP[] = {
    // Keyboard, report ID 1.
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x05, 0x07,        //   Usage Page (Keyboard)
    0x19, 0xE0,        //   Usage Minimum (Left Control)
    0x29, 0xE7,        //   Usage Maximum (Right GUI)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x01,        //   Input (Constant) - reserved byte
    0x95, 0x05,        //   Report Count (5)
    0x75, 0x01,        //   Report Size (1)
    0x05, 0x08,        //   Usage Page (LEDs)
    0x19, 0x01,        //   Usage Minimum (Num Lock)
    0x29, 0x05,        //   Usage Maximum (Kana)
    0x91, 0x02,        //   Output (Data, Variable, Absolute)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x03,        //   Report Size (3)
    0x91, 0x01,        //   Output (Constant) - LED padding
    0x95, 0x06,        //   Report Count (6)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x05, 0x07,        //   Usage Page (Keyboard)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x00,  //   Usage Maximum (255)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection

    // Consumer control, report ID 2.
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x02,        //   Report ID (2)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x03,  //   Logical Maximum (1023)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x03,  //   Usage Maximum (1023)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x00,        //   Input (Data, Array, Absolute)
    0xC0,              // End Collection
};

constexpr uint8_t HID_REPORT_ID_KEYBOARD = 1;
constexpr uint8_t HID_REPORT_ID_CONSUMER = 2;
constexpr size_t MAX_HELD = 16;

NimBLEServer *server = nullptr;
NimBLEHIDDevice *hidDevice = nullptr;
NimBLECharacteristic *keyboardInput = nullptr;
NimBLECharacteristic *consumerInput = nullptr;

bool connectedFlag = false;
bool capsLockFlag = false;

struct HeldKey {
  uint8_t mod;
  uint16_t code;
};

HeldKey held[MAX_HELD];
size_t heldCount = 0;

uint16_t sentConsumerUsage = 0;
uint32_t consumerReleaseAt = 0;

uint8_t sentModifiers = 0;
uint8_t sentKeys[6] = {0};

void sendKeyboardReport() {
  if (keyboardInput == nullptr) return;  // called before begin()

  uint8_t modifiers = 0;
  uint8_t keys[6] = {0};
  size_t keyCount = 0;

  for (size_t i = 0; i < heldCount; i++) {
    const uint16_t code = held[i].code;
    modifiers |= held[i].mod;
    if (code >= 0xE0 && code <= 0xE7) {
      modifiers |= (uint8_t)(1u << (code - 0xE0));
      continue;
    }
    if (code == KEY_NONE || IS_CONSUMER(code) || IS_LAYER_ACT(code)) continue;
    if (keyCount < 6) keys[keyCount++] = (uint8_t)code;
  }

  bool changed = (modifiers != sentModifiers);
  for (size_t i = 0; i < 6; i++) {
    if (keys[i] != sentKeys[i]) changed = true;
  }
  if (!changed) return;

  sentModifiers = modifiers;
  memcpy(sentKeys, keys, sizeof(sentKeys));

  uint8_t report[8] = {modifiers, 0, keys[0], keys[1], keys[2], keys[3], keys[4], keys[5]};
  keyboardInput->setValue(report, sizeof(report));
  keyboardInput->notify();
}

void sendConsumerUsage(uint16_t usage) {
  if (consumerInput == nullptr) return;  // called before begin()
  if (usage == sentConsumerUsage) return;
  sentConsumerUsage = usage;

  uint8_t report[2] = {(uint8_t)(usage & 0xFF), (uint8_t)(usage >> 8)};
  consumerInput->setValue(report, sizeof(report));
  consumerInput->notify();
}

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *, NimBLEConnInfo &) override { connectedFlag = true; }

  void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override {
    connectedFlag = false;
    // Forget everything that was down, otherwise a key held across a
    // reconnect comes back stuck.
    heldCount = 0;
    sentModifiers = 0;
    memset(sentKeys, 0, sizeof(sentKeys));
    sentConsumerUsage = 0;
    NimBLEDevice::startAdvertising();
  }
};

class OutputReportCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *chr, NimBLEConnInfo &) override {
    std::string v = chr->getValue();
    if (v.size() >= 1) capsLockFlag = (v[0] & 0x02) != 0;
  }
};

ServerCallbacks serverCallbacks;
OutputReportCallbacks outputCallbacks;

}  // namespace

bool hid::begin(const char *deviceName) {
  NimBLEDevice::init(deviceName);

  server = NimBLEDevice::createServer();
  server->setCallbacks(&serverCallbacks, false);
  server->advertiseOnDisconnect(true);

  hidDevice = new NimBLEHIDDevice(server);
  hidDevice->setManufacturer("MacroPad");
  hidDevice->setPnp(0x02, 0x1d6b, 0x0001, 0x0100);
  hidDevice->setHidInfo(0x00, 0x02);
  hidDevice->setReportMap(REPORT_MAP, sizeof(REPORT_MAP));

  keyboardInput = hidDevice->getInputReport(HID_REPORT_ID_KEYBOARD);
  consumerInput = hidDevice->getInputReport(HID_REPORT_ID_CONSUMER);
  if (keyboardInput == nullptr || consumerInput == nullptr) return false;

  hidDevice->getOutputReport(HID_REPORT_ID_KEYBOARD)->setCallbacks(&outputCallbacks);
  hidDevice->setBatteryLevel(100);

  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->setAppearance(HID_KEYBOARD);
  adv->addServiceUUID(hidDevice->getHidService()->getUUID());
  adv->setName(deviceName);

  server->start();
  NimBLEDevice::startAdvertising();
  return true;
}

bool hid::connected() { return connectedFlag; }
bool hid::capsLock() { return capsLockFlag; }

void hid::press(uint8_t mod, uint16_t code) {
  if (code == KEY_NONE) return;

  for (size_t i = 0; i < heldCount; i++) {
    if (held[i].mod == mod && held[i].code == code) return;  // already down
  }
  if (heldCount == MAX_HELD) return;

  held[heldCount].mod = mod;
  held[heldCount].code = code;
  heldCount++;

  if (IS_CONSUMER(code)) {
    sendConsumerUsage((uint16_t)(code & 0x03FF));
    consumerReleaseAt = 0;  // held until release() or pulse()
  } else {
    sendKeyboardReport();
  }
}

void hid::release(uint8_t mod, uint16_t code) {
  for (size_t i = 0; i < heldCount; i++) {
    if (held[i].mod != mod || held[i].code != code) continue;

    for (size_t j = i; j + 1 < heldCount; j++) held[j] = held[j + 1];
    heldCount--;

    if (IS_CONSUMER(code)) {
      bool sameStillHeld = false;
      for (size_t j = 0; j < heldCount; j++) {
        if (held[j].code == code) sameStillHeld = true;
      }
      if (!sameStillHeld) sendConsumerUsage(0);
    } else {
      sendKeyboardReport();
    }
    return;
  }
}

void hid::releaseAll() {
  heldCount = 0;
  sendConsumerUsage(0);
  sendKeyboardReport();
}

void hid::pulse(uint16_t code, uint16_t ms) {
  if (!IS_CONSUMER(code)) return;
  sendConsumerUsage((uint16_t)(code & 0x03FF));
  consumerReleaseAt = millis() + ms;
  if (consumerReleaseAt == 0) consumerReleaseAt = 1;
}

void hid::tick() {
  if (consumerReleaseAt != 0 && (int32_t)(millis() - consumerReleaseAt) >= 0) {
    consumerReleaseAt = 0;
    sendConsumerUsage(0);
  }
}
