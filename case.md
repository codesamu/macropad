# Case — low-profile open tray

`case.sc` is a single-body SolidCraft design: a shallow tray that protects the PCB's sides and
bottom while leaving the whole top open. Keys, encoder, ESP32-C6 module and the PCB itself stay
visible, and nothing in the case can touch a knob fitted to the encoder.

Built for transparent PC filament: the walls are 1.6 mm — exactly four 0.4 mm perimeters — so they
print solid with no infill to scatter light.

## Coordinate frame

Board-local millimetres, taken from the KiCad file:

- origin = PCB top-left corner `(137.76, 65.954)` on the board's top face
- **X** 0 → 100 mm (right)
- **Y** 0 → −60 mm (front edge to back edge, negative as in the STEP export)
- **Z** 0 = PCB top face, +Z up

The board outline is a plain **100 × 60 mm rectangle** — it has no corner radius, so the pocket
is square.

## Geometry

| | |
|---|---|
| Outside | 104.0 × 64.0 × 9.8 mm |
| Wall | 1.6 mm along the sides (= 4 × 0.4 mm perimeters); ~1.2 mm at the 45° of each corner (the boss backs it) |
| Outer corner radius | 2.5 mm — a tight round that keeps 1.2 mm of wall at the 45°; the Ø5 bosses stand 1.1 mm inside the straight walls |
| PCB pocket | 100.8 × 60.8 mm, **square** corners (0.4 mm board clearance, PC-shrink allowance) |
| PCB support | 2.0 mm perimeter ledge, top at z = −1.6 |
| Under-board pocket | 96.0 × 56.0 mm, z = −5.2 … −1.6 (clears diodes/solder joints) |
| M2 bosses | 4 × Ø5, z = −5.2 … −1.6, at the PCB holes |
| M2 pilots | 4 × Ø1.6 × 2.8 mm deep, centred on the board's holes |
| Screw-head relief | Ø4.4 scallop at each pilot, z = 0 … +3, cut into the corner wall (admits heads up to Ø4.3) |
| Floor | 1.6 mm (z = −6.8 … −5.2) — four perimeters, like the walls |
| Rim | 3 mm above the PCB top (`rim_above_pcb` parameter), 0.3 mm round on all edges |
| Total height | 9.8 mm |

The pocket corners stay square to match the board, and that forces the corner geometry. The M2
holes sit only 1.99 mm from the pocket corner, so the outer round and the boss diameter are sized
together. A tight 2.5 mm round leaves 1.2 mm of wall at the 45° — three perimeters, against 1.6 mm
on the straight sides, where the Ø5 bosses stand 1.1 mm inside them. A larger round cuts the
corner back towards the boss and thins that 45° wall towards a single perimeter, so the corner is
kept tight on purpose.

Each pilot has a Ø4.4 scallop cut into the corner wall from the PCB top (z = 0) up to the rim.
It removes only the wall a screw head would otherwise hit, leaves ≥1.3 mm of outer skin, and
never touches the boss or the support surface, so the board still rests on the full ledge.

The rim loops carry a 0.3 mm fillet all the way round (1.0 mm flat left on top); the corner wall is
only 1.2 mm wide, so a larger round would eat itself. The bottom edge
is left flat for bed adhesion. There is no lid, plate, key opening or display hood — the 3 mm rim is below the
5 mm Choc switch bodies and 16 mm clear of the encoder, so the knob is unobstructed and the
module's USB-C port needs no cutout.

## M2 mounting

The four PCB holes at `(1.59, −1.646)`, `(98.41, −1.646)`, `(1.59, −58.355)`, `(98.41, −58.355)`
each get a boss flush with the ledge top and a Ø1.6 pilot. Use **M2 × 4 thread-forming (self-tapping)
screws** — the 1.6 pilot is sized for that, and 4 mm gives ~2.4 mm of engagement in the 2.8 mm
pilot without bottoming out. Do not overtighten in PC; it is brittle.

- Screw heads: the Ø4.4 relief clears any M2 head up to Ø4.3, so a standard Ø3.8 pan head seats
  flat on the board with ≈0.3 mm to the wall — no reaming needed.
- Heat-set inserts instead: enlarge the bosses to Ø8 and use a Ø3.2 insert hole; there is not
  enough material at Ø5 for an insert.

## Print (transparent PC)

- Dry the filament: 4–6 h at 80 °C, print from a dry box if possible.
- Nozzle 260–290 °C, bed 100–110 °C, enclosure strongly recommended; 30–40 mm/s, low or no part
  cooling, 0.2 mm layers.
- Perimeters: 4 at 0.4 mm line width. The 1.6 mm wall and floor are exactly four lines, so it prints 100 %
  dense — together with dry filament that is what makes clear PC read as clear. 2–3 perimeters
  would leave a gap for infill and turn the walls cloudy.
- Print as modelled: floor down, open side up. No supports. A brim helps on a large flat PC part.
- The M2 pilots print vertically and need no drilling; chase them with a 1.6 mm bit if tight.

## Assembly

1. Solder the 2×9 female headers to the PCB and the male headers to the module.
2. Drop the PCB into the tray; its edges land on the ledge and its holes line up with the bosses.
3. Fit four M2 × 4 screws from above, just snug.
4. Plug the module into the headers. No case part is above the PCB, so the module can be pulled
   straight up at any time.

## Open items

- The pocket is 0.8 mm larger than the board (0.4 mm per side) to absorb PC shrink. If your
  slicer applies XY shrinkage compensation the fit ends up ~0.8 mm loose overall; dry-fit the real
  board before printing the final part either way.
- The 2.0 mm ledge clears every pad and solder joint on the back: the closest pad to the cut edge
  is 1.4 mm from it (MOD1, 3.4 mm from the board's right edge), so nothing lands on the ledge.
