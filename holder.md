# Holder — clamp-on, 45° cradle

`holder.sc` is the SolidCraft design: **two bodies**, `Holder` (clamp + spine + gusset + cradle)
and `Screw` (the printed M16 bolt). It clamps to the front edge of a monitor riser and holds the
MacroPad case **at 45° to the bench** — the panel tipped up and toward you, half way between flat
on the desk and standing on edge. `holder.stl` / `holder.3mf` are the exported meshes;
`holder-iso.png` and `holder-side.png` are previews.

Built for the current `case.sc`: **104.0 × 64.0 × 9.8 mm**, which is what the pocket is cut to.
Print the case first — this part is cut to that case, not to an earlier one.

## What the clamp keeps from the reference phone holder

The clamp is modelled on a SolidWorks desk phone holder in three parts (Top, Bottom, Screw). What
this holder keeps:

- **A printed C-clamp with a printed hex-head screw** — no bolts, no nuts, no inserts.
- **A round lobe around the thread**: the reference's Ø25 disc becomes a 40 × 31 × 14 mm lobe with
  rounded ends, so the screw sits in a boss rather than a square ear.
- **An M16 × 2 modelled thread** on both the screw and the jaw — the reference's coarse printed
  thread, chosen because 2 mm of pitch in PC survives being printed and used.
- **A hex head, 22 A/F × 8 thick**, like the reference's.
- **A slim arm between the clamp and the device**: 28 × 2 mm, so the clamp reads as a separate
  block above the device, the way the reference's arm does.
- **Soft silhouette**: 6 mm and 10 mm rounds on the jaws, 8 mm on the cradle's lower corners.

## Coordinate frame

Installed millimetres, the frame the design is modelled in:

- **X** 0 = centre of the pad, ±55
- **Y** 0 = the riser's **front face**; −Y is in front of the riser (towards the user)
- **Z** 0 = the riser's **top surface**; −Z is down

The plank occupies `Y ≥ 0`, `Z −27 … 0`. The holder hangs on the plank's front face, reaches over
its top edge and under its bottom edge.

## Geometry

| | |
|---|---|
| Outside | 110 (X) × 84.9 (Y, −55.86 … +29) × 104.7 (Z, −96.66 … +8) |
| Top jaw | 40 wide × 20 deep (y −2 … 18) × 8 thick (z 0 … 8), 6 mm rounded ends — underside is the clamp face on the plank's top |
| Spine | 28 wide (x ±14) × 2 thick (y −2 … 0) × 50 tall (z 0 … −50) — its **front face is flush with both jaws' front faces at y −2** |
| Gusset | 28-wide triangular web (z −43 … −56, out to y −13) tying the spine's lower end into the cradle's back |
| Back rib | 28 wide × 4 thick along the cradle's back (u 15 … 67) — stiffens the 3 mm floor and carries the spine's load into it |
| Screw jaw | 40 wide × 31 deep (y −2 … 29) × 14 thick (z −44 … −30), 10 mm rounded ends |
| Clamp opening | **30 mm** — a 27 mm plank plus 3 mm of take-up; usable **22 … 36 mm** |
| Screw | M16 × 2 printed thread, shaft Ø15.6 × 22 long, hex head 22 A/F × 8 |
| Jaw thread | M16 × 2 through 14 mm of PC (Ø16 bore, modelled thread narrows it to the 13.83 mm minor) |
| Cradle | 110 wide × 67 long × 8 thick, set at **45°**, 8 mm lower corners |
| Cradle angle | **45°** to the bench and to the riser's face — the keys look up and straight at you |
| Pad pocket | 104.6 × 66 mm, **5 mm deep**, square corners, 3 mm floor, 2.7 mm side walls, 3 mm lip at the bottom of the slope; open at the top of the slope so the case drops straight in |
| Seat (the plane the case sits on) | pocket floor at `y = z + 42.21`; the mouth — the cradle's front face — at `y = z + 35.14` |
| Volume / mass | Holder 52.2 cm³ → **67 g** in PC · Screw 7.1 cm³ → **9.2 g** |

The cradle is a plain open tray cut into a 45° plate: the case drops in square to the panel, sits
on the 3 mm floor, is held by 2.7 mm walls on both sides and the 3 mm lip at the lower edge, and
lifts straight out. Nothing is above the PCB, so the keys, keycaps and encoder are clear.

## Where the pad sits

The panel is a flat 45°: the case's **USB-C edge (its Y0 edge) is at the top of the slope**, 47 mm
below the riser's top, and its near edge is 94 mm below the riser's top and 52 mm in front of the
riser's face. So the pad leans out from under the shelf toward you, its top edge tucked in under
the clamp and its bottom edge in open air above the desk.

The clamp itself never touches the pad: the cradle's top edge is at (y −2.8, z −49.3), the back rib
tops out 0.7 mm in front of the riser's face, and both jaws are behind and above the panel.

## Cable

The ESP32-C6 module is on the **right** of the board (x 76 … 97 board-local → **x +26 … +47** here),
and its USB-C socket is on the case's Y0 edge — the edge at the **top of the slope**. So the plug
goes in from above-behind at about **x +37, y −4, z −46**, pointing up and back:

- It leaves at the **top edge, on the right**, and turns immediately: the socket faces up-slope, so
  the cable leaves over the cradle's top edge rather than being trapped against the panel.
- The whole run stays **beside and below the clamp**. The clamp is only 40 mm wide (x ±20), so at
  x +37 the plug body and cable have 17 mm of clear air outside it — the spine (x ±14) and the
  back rib (x ±14) are further away still.
- It drops **under the plank** at z ≈ −33, i.e. 6 mm below the plank's underside and 33 mm below
  the clamp's top jaw. Nothing routes over the plank, and **the cable never goes above the clamp.**
- Nothing crosses the case: the run is entirely behind the panel's top edge.

Plug the cable in with the case seated; the socket sits at the panel's top edge, where the 5 mm
pocket is open, so the plug body clears the cradle.

## Screw clamp

1. The **top jaw** rests on the plank's top face, 18 mm back from its edge.
2. The **spine** lies flat against the plank's front face — flush with the jaw above it, no step.
3. The **screw jaw** reaches 29 mm under the plank, 30 mm below the top face.
4. The **screw** goes up through the jaw's M16 thread, **hex head underneath**. Turn the head and
   the threaded tip rises against the plank's underside.

For the 27 mm plank the tip lands exactly on its underside at z = −27, which leaves the head 5 mm
under the jaw's underside with the full 14 mm of jaw thread engaged. Snug it — 27 mm of pine or MDF
needs very little, and PC is brittle at a thread.

Below a 22 mm plank the head bottoms on the jaw before the tip arrives; above 36 mm too little
thread is left engaged.

## Print (PC)

Two parts, both print without supports in the right orientation:

- **Holder**: stand it on the **back of the tray** — the flat 110 × 67 face on the bed, the pad
  pocket open upwards, and the clamp standing 88 mm above the bed on the far side. Every overhang
  in the part is then exactly 45° (the spine, the jaws' faces, the cradle itself), so no supports
  on most printers; hang a light tree under the two clamp faces if yours is marginal at 45°.
  Add a brim: 7,400 mm² of flat PC on the bed wants help staying down.
  The one compromise of this angle: the jaw's M16 thread now prints at 45°, so its flanks
  stair-step. **Chase it with an M16 × 2 tap** — the screw's own thread prints separately with its
  axis vertical, so the working thread of the pair is the good one.
- **Screw**: hex head down, thread vertical. No supports. A 2–3 mm brim helps on the thin head.
- Dry the filament 4–6 h at 80 °C, print from a dry box.
- Nozzle 260–290 °C, bed 100–110 °C, enclosure strongly recommended; 30–40 mm/s, low or no part
  cooling, 3 perimeters, 0.2 mm layers.

## Assembly

1. Thread the screw into the jaw from below, hex head last — it should run in by hand for most of
   its length. If the jaw's thread is rough, run the tap through it first.
2. Slide the holder over the plank's front edge, top jaw on its top face.
3. Run the screw up until its tip touches the plank's underside. Snug, not cranked.
4. Drop the case into the 45° pocket, keys up, **USB-C end at the top of the slope** (against the
   clamp side).
5. Plug the USB-C cable into the module from above-behind and let it fall under the shelf, to the
   right of the clamp.

## Open items

- The cradle is cut to the **104 × 64 × 9.8 mm** case. If the case changes, the pocket
  (104.6 × 66 × 5) has to follow it: `Sketch - pad pocket` in `holder.sc`.
- The 45° angle lives in one plane, used by `Sketch - cradle`, `Sketch - pad pocket` and
  `Sketch - back rib`: origin `[0, −55.86, −91]`, `x_dir [1, 0, 0]`,
  `y_dir [0, 0.70710678, 0.70710678]`. A steeper or shallower panel is that one vector plus the
  gusset's triangle; the clamp does not move.
- The printed M16 × 2 pair is modelled at nominal, with the shaft turned down to Ø15.6 for
  clearance. Print a test pair first; if the fit is tight, tap the jaw rather than reaming it.
- The clamp needs a clear 32 mm-deep stretch under the riser's front edge. A leg or a cable tray in
  the way means sliding the holder along.
- 76 g the pair. Most of it is the 3 mm cradle floor (a 104 × 64 slab) and the 45° gusset;
  hollowing the floor's underside would save about 12 g if you want to trade stiffness for filament.
