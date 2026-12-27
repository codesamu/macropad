# Holder, print split — desk clamp for a 17 mm table (revision 3)

`holder-print.sc` is a **clamp-on stand** that grips the **front edge of a 17 mm table** and
holds the MacroPad case at **45°**, leaning out toward you. The clamp has no screws into the
table. Three printed bodies now, each laid on its print face in `holder-print.stl` /
`holder-print.3mf`:

| Body | Volume | Mass (PC, 1.28 g/cm³) | Print face |
|---|---|---|---|
| `Clamp` (top plate + spine + jaw with M16 × 2 thread + full-length gusset) | 80.2 cm³ | 103 g | its left side (`x = −20`) |
| `Screw` (M16 × 2 printed, hex head) | 9.2 cm³ | 12 g | hex head down (`z = −61`) |
| `Cradle` (45° pad pocket) | 25.1 cm³ | 32 g | its flat back |
| **Total** | **114.6 cm³** | **≈ 147 g** | |

Extra hardware: **2 × M3 × 8 pan-head screws** (DIN 7985, head Ø5.6 × 1.3) join the cradle to
the clamp. Nothing else.

## Revision 3 — what changed

1. **The screw jaw is part of the clamp.** It is one body with the spine, top plate and gusset
   (the dovetail tongue and groove are gone). The clamp prints as one piece on its left side
   (`x = −20`), so the jaw prints with it. No jaw to slide on.
2. **The jaw's thread is opened up to take an old screw.** The clamp's internal thread is now
   cut **0.45 mm** larger on the radius. A screw made in revision 1 (nominal M16 × 2, no
   clearance) turns in it with **0.45 mm radial clearance** (0.9 mm on diameter, 0.225 mm on the
   flanks). The revision-2 screw (0.2 mm smaller) fits with 0.65 mm radial clearance. Pitch and
   flank angle are unchanged (M16 × 2, 16 mm engagement in the jaw).
3. **Top plate shortened by the user:** the plate is now **90 mm long** (`y = −6 … 84`), cut
   from the back end. All other geometry is as in revision 2.

## Revision 2 changes (kept)

- Snap posts, slits and relief pockets are gone. The joint is **two M3 screws** through the
  cradle floor into pilot holes in the gusset.
- The gusset is a **full-length 45° plate** behind the whole cradle back (63 mm long, 34 mm
  wide, 8 mm thick), flush with the clamp's left side (`x = −20` … `+14`) so it prints on the
  bed.
- Cradle holes: **Ø3.6 through** (was Ø3.4) and **Ø6.6 × 1.6 counterbore** (was Ø6 × 1.6).

## Frame

Installed millimetres:

- **X**: 0 = centre of the pad, ±55.
- **Y**: 0 = the table's **front edge**; **+Y** is back over the table, −Y is in front.
- **Z**: 0 = the **table top**; the table underside is at **z = −17**.

## Geometry

| | |
|---|---|
| Top plate | 40 wide (x ±20) × **90 deep (y −6 … 84)** × 8 thick (z 0 … 8) |
| Spine | 40 wide × 6 thick (y −6 … 0) × z −43 … 8, flush with the table front edge |
| Clamp opening | **27 mm** (z 0 … −27); **10 mm** take-up on the 17 mm table |
| Jaw (part of `Clamp`) | 40 wide × 40 deep (y 0 … 40) × 16 thick (z −43 … −27); top face at z = −27 is the clamp face under the table |
| Jaw thread | M16 × 2 internal, **+0.45 mm radial clearance**, axis at (0, 22), through the 16 mm jaw, 0.3 mm chamfered ends |
| Gusset (part of `Clamp`) | 45° plate, 34 wide (x −20 … +14) × 63 long × 8 thick; front face on `y − z = 46.736` (0.2 mm behind the cradle back at `y − z = 46.454`) |
| Gusset pilot holes | 2 × **Ø2.7 through** at x ±8, 56.5 mm up the cradle back from its bottom edge (10.5 mm below its top edge) |
| Screw | M16 × 2 printed, shaft Ø15.6 × 36 (z −17 … −53), hex head **22 A/F × 8** (z −61 … −53), tip at z = −17 on the 17 mm table underside; external thread −0.2 mm clearance |
| Cradle | 110 wide × 67 long × 8 thick at **45°**, 8 mm lower corners |
| Pad pocket | 104.6 × 66 mm, 5 mm deep, square corners, 3 mm floor, 2.7 mm walls, 3 mm lip at the bottom; open at the top of the slope |
| Cradle holes | 2 × at x ±8, 56.5 mm up the back: Ø3.6 through + Ø6.6 × 1.6 counterbore from the pocket floor |

## Holding mechanism

1. The **top plate** lies flat on the table top (6 mm over the front edge, 84 mm back over the
   table).
2. The **spine** hangs down the table's front face; the **jaw** sits under the table.
3. The **screw** threads up through the jaw; its tip presses the table's underside while the top
   plate presses the top. Nothing is driven into the table.
4. The **cradle** is held flat against the gusset by two M3 × 8 screws; the case drops into the
   45° pocket, USB-C end at the top of the slope.

## Print

Three parts, no supports needed:

1. **Clamp** — lay it on its **left side** (`x = −20`, 40 mm tall). Top plate, spine, jaw and
   the whole gusset lie on the bed. The thread hole is then **horizontal** (axis along the
   bed): the top of the Ø16 bore is an overhang. Print it a little slower there and run the old
   screw in by hand; if the first turn is stiff, clean the bore's crown with a knife or run an
   M16 × 2 tap through it. Add a small brim if your printer curls the plate.
2. **Screw** — hex head down, shaft vertical. 2–3 mm brim on the head.
3. **Cradle** — pocket up, flat on its back. Brim 5 mm recommended.

PC settings: dry 4–6 h at 80 °C, nozzle 260–290 °C, bed 100–110 °C, enclosure, 30–40 mm/s, low
or no part cooling, 3 perimeters, 0.2 mm layers.

## Assembly and removal

1. **Screw into clamp** from below, hex head last: the thread is in the clamp's jaw. It should
   go in by hand with light finger force and no side wobble.
2. **Onto the table:** top plate on the table top, spine against the table's front edge, jaw
   under the table. Run the screw up until the tip touches the table's underside. Snug, not
   cranked; the head hangs in the open below the jaw.
3. **Cradle onto clamp.** Press the cradle's back flat against the gusset and line the two Ø3.6
   holes up with the two Ø2.7 pilot holes. Drive the two M3 × 8 pan-head screws from inside the
   pocket until the heads sit in the Ø6.6 counterbores, flush with the pocket floor.
4. **Case** into the 45° pocket, keys up, USB-C end at the top of the slope; the cable drops out
   under the table, to the right of the clamp.

## Reusing old parts

- **Screw from revision 1** (nominal, no clearance): fits the new jaw (0.45 mm radial gap).
  Revision-2 screw also fits (0.65 mm gap).
- **Cradle already printed**: the outline and pocket are unchanged; drill its two through holes
  to Ø3.6 mm and the two counterbores to Ø6.6 mm (1.6 deep) to take the M3 screws.
- **Clamp from revision 1 or 2**: does not fit (it has the old separate jaw with snap posts).

## Open items

- Checked in CAD only: 3 bodies closed and separate, the screw clears the clamp thread, the
  cradle back is 0.06 mm clear of the gusset, exports lie on their print faces. Revision 3 has
  not been printed yet.
- The clamp fits tables about **8 … 27 mm** thick (27 mm opening, 10 mm screw take-up).
- The cradle pocket is cut to the **104 × 64 × 9.8 mm** case; if the case changes, edit
  `Sketch - pad pocket` in `holder-print.sc`.
- The 0.2 mm gap between the cradle back and the gusset is intentional; keep it when editing.
- The `Clamp` print face is the merged side face at `x = −20`. If that face is edited, set the
  print face again before exporting.
