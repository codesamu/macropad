// webui.cpp - serves data/index.html plus a tiny REST API.
#include "webui.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.h"
#include "hid_keys.h"

namespace {

WebServer server(80);
DNSServer dnsServer;

int8_t layerRequest = -1;
bool configChanged = false;
uint8_t stateLayer = 0;
bool stateBle = false;
String keycodeJson;

void buildKeycodeJson() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (size_t i = 0; i < HID_KEY_TABLE_LEN; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["k"] = HID_KEY_TABLE[i].code;
    o["n"] = HID_KEY_TABLE[i].name;
  }
  serializeJson(doc, keycodeJson);
}

void sendJson(int code, const String &body) { server.send(code, "application/json", body); }

void handleRoot() {
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    server.send(500, "text/plain",
                "index.html missing from LittleFS.\nRun: pio run -t uploadfs");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

// Heading and label fonts, self-hosted so the AP works without internet.
void sendFont(const char *path) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    server.send(404, "text/plain", "font missing");
    return;
  }
  server.streamFile(file, "font/woff2");
  file.close();
}

void handleAkiraFont() { sendFont("/akira-expanded.woff2"); }
void handleSwitzerFont() { sendFont("/switzer-latin.woff2"); }

void handleConfigGet() { sendJson(200, config::asJson()); }

void handleConfigPost() {
  const String body = server.arg("plain");
  const bool ok = config::applyJson((const uint8_t *)body.c_str(), body.length());
  if (ok) configChanged = true;
  sendJson(ok ? 200 : 400, ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void handleKeycodes() { sendJson(200, keycodeJson); }

void handleState() {
  char buf[96];
  snprintf(buf, sizeof(buf),
           "{\"layer\":%u,\"ble\":%s,\"layers\":%u,\"ip\":\"%s\"}", stateLayer,
           stateBle ? "true" : "false", config::get().layerCount,
           WiFi.softAPIP().toString().c_str());
  sendJson(200, String(buf));
}

void handleLayer() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
    sendJson(400, "{\"ok\":false}");
    return;
  }
  int index = doc["index"] | -1;
  if (index < 0 || index >= config::get().layerCount) {
    sendJson(400, "{\"ok\":false}");
    return;
  }
  layerRequest = (int8_t)index;
  sendJson(200, "{\"ok\":true}");
}

// Captive portal. The DNS server below answers every name with the pad's own
// address, so whatever the client asked for arrives here; anything that is not
// one of our pages is bounced to the config GUI. That is exactly the check
// macOS, iOS, Android and Windows run when they join a network
// (captive.apple.com/hotspot-detect.html, .../generate_204,
// www.msftconnecttest.com/connecttest.txt), so each of them treats the pad as a
// network that wants a login page and shows its "Sign in to network" sheet.
void handleCaptive() {
  // Keep the API honest: a wrong endpoint is a 404, not a redirect.
  if (server.uri().startsWith("/api/")) {
    sendJson(404, "{\"ok\":false}");
    return;
  }

  const String target = String("http://") + WiFi.softAPIP().toString() + "/";
  server.sendHeader("Location", target, true);
  server.sendHeader("Cache-Control", "no-store");
  server.send(302, "text/plain", "");
}

void handleReset() {
  config::loadDefaults();
  config::save();
  configChanged = true;
  layerRequest = 0;
  sendJson(200, "{\"ok\":true}");
}

}  // namespace

void webui::begin() {
  const Config &cfg = config::get();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(cfg.apSsid, cfg.apPass);

  if (MDNS.begin("macropad")) {
    MDNS.addService("http", "tcp", 80);
  }

  // Every DNS name resolves to the pad, which is what turns the AP into a
  // captive portal; the redirect that goes with it is handleCaptive().
  dnsServer.start(53, "*", WiFi.softAPIP());

  buildKeycodeJson();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/akira-expanded.woff2", HTTP_GET, handleAkiraFont);
  server.on("/switzer-latin.woff2", HTTP_GET, handleSwitzerFont);
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  server.on("/api/keycodes", HTTP_GET, handleKeycodes);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/layer", HTTP_POST, handleLayer);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.onNotFound(handleCaptive);

  server.begin();
}

void webui::tick() {
  dnsServer.processNextRequest();
  server.handleClient();
}

int8_t webui::takeLayerRequest() {
  const int8_t r = layerRequest;
  layerRequest = -1;
  return r;
}

bool webui::takeConfigChanged() {
  if (!configChanged) return false;
  configChanged = false;
  return true;
}

void webui::setState(uint8_t layerIndex, bool bleConnected) {
  stateLayer = layerIndex;
  stateBle = bleConnected;
}
