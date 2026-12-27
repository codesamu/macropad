# Keycaps — blank Choc v1, 17.5 mm pitch

`keycap.sc` is the SolidCraft design: **12 blank keycaps** (one 4 × 3 grid, the
macropad's 12 keys at the real 17.5 mm pitch). Each keycap is its own body
(`Keycap`, `Keycap (2)` … `Keycap (12)`), and every body shares the same
parameters.

Why not the "normal" Choc caps: the 1u caps in `Choc-v1-keycaps.3mf` (KEA
profile, 28 mm spaced set) have an **18 × 18 mm base** and **16.1 × 16.1 mm
top**. On this board the keys are **17.5 mm apart both ways**, so a base of
18 mm is 0.5 mm wider than one key slot — neighbours overlap and the caps
rub on each other as soon as one is pressed. These caps are 15.6 mm across the
base, which leaves **1.9 mm clear between caps** (4.1 mm at the top).

## Geometry

All sizes in millimetres. Base plane is z = 0, +Z up, cap centred on the origin.

| | |
|---|---|
| Base footprint | 15.6 × 15.6, corner R2.4 |
| Top footprint | 13.4 × 13.4, corner R1.8 |
| Body height | 3.0 (z 0 … 3.0), sides taper 1.1 per side (20.1° from vertical) |
| Top rim | R1.0 round; flat blank top (≈ 11.4 × 11.4 flat area) |
| Base edge | R0.4 round |
| Stem — two prongs | 2.95 (X) × 1.15 (Y) × 2.14 long, below the base (z −2.14 … 0) |
| Prong centres | y = ±2.85 → **5.70 apart**, centred on the switch axis |
| Prong roots | R0.35 fillet where each prong meets the cap underside |
| Prong tips | 0.2 chamfer on the bottom edges, to lead into the switch |
| Overall height | 5.14 (prongs to top face) |
| Volume / mass | 626.5 mm³ → **0.81 g** per cap at SolidCraft's 1.29 g/cm³ · **9.70 g** for all 12 |
| Pitch (set) | 17.5 × 17.5, 4 columns × 3 rows, gap 1.9 at base / 4.1 at top |

The stem is the Choc v1 **two-prong** mount, not an MX cross: two rectangular
prongs that go into the two vertical slits of the Kailh PG1350 stem. The prong
size, spacing and length come from the KEA cap in `Choc-v1-keycaps.3mf`
(2.95 × 1.15, centres ±2.85, 2.14 below the base), so the fit is the same as
the caps that already hold on these switches — only the outside is smaller.

## Encoder check

The bottom-right key (R3C4) sits 14.75 mm from the encoder shaft axis. With a
7.8 mm cap half-width, the cap edge stands **6.95 mm** from the axis, so a knob
up to **Ø13.9 mm** clears the keycap. A Ø15 mm knob would touch it; check the
knob you fit.

## Design parameters (`keycap.sc`)

`cap_base` 15.6 · `cap_top` 13.4 · `cap_height` 3.0 · `corner_base` 2.4 ·
`corner_top` 1.8 · `prong_w` 2.95 · `prong_t` 1.15 · `prong_len` 2.14 ·
`prong_y` 2.85 · `fillet_top` 1.0 · `fillet_base` 0.4 · `fillet_root` 0.35 ·
`chamfer_tip` 0.2 · `key_pitch` 17.5

Change `cap_base` and the whole grid follows (`key_pitch` controls the gaps).
A `cap_base` above 17.5 − 1.0 = 16.5 starts eating into the free play.

## Files

| File | What |
|---|---|
| `keycap.sc` | SolidCraft design, 12 bodies, timeline editable |
| `keycap.stl`, `keycap.3mf` | print files, **already laid top-face down** (z 0 … 5.14), 12 separate caps, no supports needed |
| `keycap.step` | CAD export, as modelled (cap upright, prongs down) |

## Print

- Print **top face down** (the STL/3MF exports are already in this orientation).
  The flat blank top gives a clean first layer and a smooth finger face.
- No supports. 0.2 mm layers, 3–4 perimeters, 4–5 top/bottom layers (or 100 %
  infill — each cap is small).
- The two prongs are the fragile part: they print standing up, so layer
  bonding matters. Print them at normal speed, not fast, and do not use a
  poorly calibrated PETG/PLA profile. PETG or PLA both work; PC is overkill
  and more brittle at the prongs.
- Fit test: print the first layers/caps and push one on a switch before
  committing to the full set. Pull caps off **straight up, gently** — do not
  twist, the prongs can snap.

## Open items

- Fit is inherited from the KEA prong dimensions (nominal, no extra printer
  clearance added). If your printer makes them tight, shave `prong_w` and
  `prong_t` by 0.05 (not `prong_y` — that sets the two-slit spacing).
- The 12 caps are at the true 17.5 mm grid so the set shows the real gaps;
  separate them in the slicer if you want to print fewer at a time.
