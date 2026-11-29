# Case — low-profile open tray

`case.sc` is a single-body SolidCraft design: a shallow tray that protects the PCB's sides and
bottom while leaving the whole top open. Keys, encoder, ESP32-C6 module and the PCB itself stay
visible, and nothing in the case can touch a knob fitted to the encoder.

Built for transparent PC filament.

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
| Outside | 106.4 × 66.4 × 9.8 mm |
| Wall | 3.0 mm along the sides; 2.2 mm at the 45° of each corner (the boss fills it) |
| Outer corner radius | 5.0 mm — large enough to enclose the Ø6 screw bosses |
| PCB pocket | 100.4 × 60.4 mm, **square** corners (0.2 mm board clearance) |
| PCB support | 2.3–2.5 mm perimeter ledge, top at z = −1.6 |
| Under-board pocket | 95.8 × 55.6 mm, z = −4.8 … −1.6 (clears diodes/solder joints) |
| M2 bosses | 4 × Ø6, z = −4.8 … −1.6, at the PCB holes |
| M2 pilots | 4 × Ø1.6 × 2.8 mm deep, centred on the board's holes |
| Floor | 2.0 mm (z = −6.8 … −4.8) |
| Rim | 3 mm above the PCB top (`rim_above_pcb` parameter), 0.8 mm round on both edges |
| Total height | 9.8 mm |

The pocket corners stay square to match the board. The outside corners are 5 mm because the M2
holes sit only 1.79 mm from the pocket corner: a 3 mm corner leaves no material around them,
while a 5 mm corner encloses each Ø6 boss with about 1.7 mm of skin and nothing shows on the
outside. The straight walls are still exactly 3 mm; the corner tapers to 2.2 mm at the diagonal,
where the boss backs it up.

The rim loops carry a 0.8 mm fillet (1.4 mm flat left on top). The bottom edge is left flat for
bed adhesion. There is no lid, plate, key opening or display hood — the 3 mm rim is below the
5 mm Choc switch bodies and 16 mm clear of the encoder, so the knob is unobstructed and the
module's USB-C port needs no cutout.

## M2 mounting

The four PCB holes at `(1.59, −1.646)`, `(98.41, −1.646)`, `(1.59, −58.355)`, `(98.41, −58.355)`
each get a boss flush with the ledge top and a Ø1.6 pilot. Use **M2 × 4 thread-forming (self-tapping)
screws** — the 1.6 pilot is sized for that, and 4 mm gives ~2.4 mm of engagement in the 2.8 mm
pilot without bottoming out. Do not overtighten in PC; it is brittle.

- Screw heads: the hole is 1.59 mm from the board edge, so a Ø3.8 pan head just kisses the 3 mm
  pocket wall (≈0.1 mm). Use Ø3.5 low-profile heads, or ream the corner slightly, if that matters.
- Heat-set inserts instead: enlarge the bosses to Ø8 and use a Ø3.2 insert hole; there is not
  enough material at Ø6 for an insert.

## Print (transparent PC)

- Dry the filament: 4–6 h at 80 °C, print from a dry box if possible.
- Nozzle 260–290 °C, bed 100–110 °C, enclosure strongly recommended; 30–40 mm/s, low or no part
  cooling, 3 perimeters, 0.2 mm layers.
- Print as modelled: floor down, open side up. No supports. A brim helps on a large flat PC part.
- The M2 pilots print vertically and need no drilling; chase them with a 1.6 mm bit if tight.

## Assembly

1. Solder the 2×9 female headers to the PCB and the male headers to the module.
2. Drop the PCB into the tray; its edges land on the ledge and its holes line up with the bosses.
3. Fit four M2 × 4 screws from above, just snug.
4. Plug the module into the headers. No case part is above the PCB, so the module can be pulled
   straight up at any time.

## Open items

- The board sits on the ledge with 0.2 mm wall clearance; check this against the real PCB and open
  the pocket to 100.6 × 60.6 if it is tight.
- The ledge is 2.3–2.5 mm wide; keep components/solder joints off the board's outer 2.5 mm or
  widen the under-board pocket.
- A 3.8 mm screw head overhangs the pocket wall by ~0.1 mm at each corner (see above).
