# Holder, print split — same 45° cradle, four parts, no supports

`holder-print.sc` is the same holder as `holder.sc` — same 45° cradle, same clamp opening, same
printed M16 × 2 screw, same cable route — cut into **four bodies** so each one prints in its
strongest direction with **no supports at all**, and the cradle **clicks onto the clamp** with no
hardware at all:

| Body | Volume | Mass (PC) | Prints on |
|---|---|---|---|
| `Cradle` | 25.2 cm³ | 32.3 g | its flat back, pocket up |
| `Clamp` | 12.6 cm³ | 16.2 g | its top-jaw face |
| `Screw jaw` | 12.2 cm³ | 15.7 g | its underside, bore vertical |
| `Screw` | 7.1 cm³ | 9.1 g | hex head down, thread vertical |
| **Total** | **57.1 cm³** | **73 g** | |

`holder.sc` is untouched — it is the one-piece version, and it still prints (with the jaw's thread
at 45° and a support patch under the clamp). Use this file when you want the parts clean.

`holder-print.stl` / `holder-print.3mf` are the exports; the 3MF keeps the four bodies as separate
objects, so a slicer imports them as four parts. Both are written **already lying on their print
faces** (the print orientation is stored in the design, one print face per body), so the parts arrive
on the bed in the orientations listed above — no rotating in the slicer.

## What changed against `holder.sc`

Everything that defines the holder is identical: the 45° plane, the 104.6 × 66 × 5 pocket, the
30 mm clamp opening, the M16 × 2 pair, the 40 mm jaws, the 28 mm spine, the cable clearance at
x +37. The differences are only what the split needs:

- **The cradle is its own body.** Its back is now a plain flat plate — the 28 × 4 back rib is gone
  (it was there to carry the one-piece spine's load; the screws do that now).
- **The clamp is its own body**: top jaw + spine + gusset + dovetail tongue.
- **The screw jaw is its own body**, so its M16 thread prints with the bore vertical instead of at
  45°. This is the main win: the working thread no longer stair-steps.
- **The spine is 12.45 mm longer** (z 0 … −62.45 instead of −50) and the **gusset moved back**
  (hypotenuse at `y − z = 46.73`, 0.2 mm behind the cradle's back at 46.45) so the two bodies meet
  without touching.
- **Two split snap posts** join clamp to cradle — press the cradle on and it clicks; no screws, no
  hardware.
- **A vertical dovetail** joins the screw jaw to the clamp, no hardware.

## Joint 1 — cradle clicks onto the clamp: 2 snap posts, no hardware

The clamp's gusset sits behind the cradle's back. Instead of screws through the cradle's floor, the
gusset now carries **two split snap posts** that pass through the two Ø3.4 holes and click into
their Ø6 counterbores:

| | |
|---|---|
| Relief pocket | 7 × 12 × 4 deep in the gusset's hypotenuse, at **x ±8, 12.5 mm down from the pocket's top edge** — frees each post so it can flex |
| Post | Ø3.0 × 6.4 from the pocket floor, out through the cradle's Ø3.4 hole |
| Barb | Ø4.8 with a 32.6° lead-in taper, 1.25 mm long, square shoulder bearing on the counterbore's floor |
| Slit | 1.2 mm through each post, splitting it into two prongs that flex apart in the plane of the cradle |
| Socket | Ø3.4 × 1.4 through with a **Ø6 × 1.6 counterbore in the pocket floor** — unchanged from `holder.sc` |
| Grip | 0.8 mm of shoulder on each prong, 4 shoulders per pair; roughly 40 N to pull off |

The posts stand in relief pockets so the cradle's back still lands flat on the gusset with its
0.2 mm gap intact: the **snap carries the pull-off load, the face-to-face contact carries the
stiffness**. Nothing protrudes into the pocket — the barb tips stop 0.3 mm below the pocket floor —
so the case still sits flat on the 3 mm floor.

Press the cradle straight on: each barb's taper spreads its pair of prongs as the Ø3.4 hole rides
over it, and the prongs spring back into the Ø6 counterbore, which is the click. To take it off,
reach into the pocket with a small flat screwdriver and squeeze each post's slit, then lift the
cradle away. Both prongs bend **in the plane of the cradle's back plate**, which is the strong
direction for a part printed flat on its back — this is why the joint has no screws and still
does not crack at the layer lines.

## Joint 2 — screw jaw to clamp: vertical dovetail

No hardware. The jaw slides **down** onto the clamp from above and bottoms out:

- **Tongue** on the spine's back: 28 wide at the root, 32 at the tip, 2 mm proud, z −44 … −30.
- **Groove** in the jaw's front face: 28.4 → 32.4 wide, 2.4 deep, same z range, **closed at the
  bottom** (z −44) and open at the top.
- 0.2 mm clearance on the flanks, 0.4 mm at the bottom of the groove.

The clamping load pushes the jaw away from the spine, i.e. into the groove's floor, so the joint is
loaded in the direction that seats it. Lift the jaw off upward to remove it.

## Print

All four parts, no supports:

1. **Cradle** — lay it on its **back**, the flat 110 × 67 face on the bed, pocket up. The pocket
   walls and the 3 mm lip are all vertical, the floor is on the bed. Add a brim (7,400 mm² of flat
   PC wants help staying down). 8 mm lower corners are in the plane of the bed, so nothing overhangs.
2. **Clamp** — stand it on its **top jaw's top face** (40 × 20 mm, 769 mm² — the face that presses
   on the plank's top). The spine rises vertically, the gusset and the snap posts' tapers are the
   only slopes and all of them are 45° or steeper, the tongue is a vertical 2 mm wall. Nothing needs
   support. Do **not** lay it on the front face: the gusset projects 14 mm in front of that plane, so
   the part would rock on the gusset's tip. The jaw is an 8 mm-wide foot carrying a 70 mm tall part —
   print it slow, or add a 5 mm brim.
3. **Screw jaw** — on its **underside** (z −44), bore vertical. The M16 thread prints as a proper
   vertical thread; the dovetail groove is a vertical slot.
4. **Screw** — hex head down, thread vertical, 2–3 mm brim on the thin head.

PC settings as in `holder.md`: dry 4–6 h at 80 °C, nozzle 260–290 °C, bed 100–110 °C, enclosure,
30–40 mm/s, low or no part cooling, 3 perimeters, 0.2 mm layers.

## Assembly

1. **Cradle onto the clamp.** Hold the cradle in front of the clamp, offer the two Ø3.4 holes up to
   the two posts and press straight on until it clicks — each pair of prongs spreads as it enters the
   hole and springs out inside the Ø6 counterbore. It should seat with no rock. (To remove it, squeeze
   each post's slit from inside the pocket and lift.)
2. **Jaw onto the clamp.** Slide the jaw down over the tongue until it bottoms. It should drop on
   with light hand pressure and have no rock.
3. **Screw into the jaw** from below, hex head last.
4. Slide the holder over the plank's front edge, top jaw on its top face, and run the screw up until
   its tip touches the plank's underside. Snug, not cranked.
5. Drop the case into the 45° pocket, keys up, **USB-C end at the top of the slope**, and plug the
   cable in from above-behind; it falls under the shelf to the right of the clamp.

## Open items

- There is no hardware at all now. The snap is sized for light PC parts: if it comes off too
  easily, close the slit's 1.2 mm with a strip of tape, or warm the prongs and pinch them slightly
  inward; if it is too stiff to click, widen the slit with a knife.
- The cradle is cut to the **104 × 64 × 9.8 mm** case; if the case changes, `Sketch - pad pocket`
  follows it, exactly as in `holder.sc`.
- The 0.2 mm gap between the gusset and the cradle's back is what keeps the bodies separate in the
  model. It closes when the screws are tightened; do not "fix" it by moving the gusset forward, or
  the two bodies merge and the split is lost.
