# PlantHub outdoor enclosure

A weatherproof case you print yourself for the PlantHub hub (ESP32-C3
SuperMini Plus). It hangs outside near your plants, takes your own USB-C
cable, needs no soldering, and closes with two screws from below.

![Assembled](img/assembly.png)

![Exploded](img/exploded.png)

**How it keeps the rain out:** a hood slides over a raised rim on the base
plate, like a roof. Every gap between the two faces backward or downward,
and a lip at the top of the plate covers the top joint. Water running down
the hood or the wall goes past the joint instead of into it. A split rubber
(TPU) grommet seals the cable entry, and a small drain hole lets out any
condensation. The mounting screws and cable ties sit on tabs above and below
the hood, so no hole leads into the electronics.

## What you need

| Qty | Part | Notes |
|---|---|---|
| 1 | `stl/plate.stl` | base plate, ASA or PETG |
| 1 | `stl/hood.stl` | hood, ASA or PETG |
| (1) | `stl/hood_logo.stl` | *optional:* the leaf in its own colour, see [Two-colour hood](#two-colour-hood-optional) |
| 1 | `stl/grommet.stl` | two halves, **TPU 95A** |
| 1 | `stl/blank_plug.stl` | closes the antenna hole; TPU or ASA/PETG |
| 2 | M3 × 12 screws | cap head (ISO 4762) or pan head, head up to 5.6 mm wide |
| 2 | M3 hex nuts | 5.5 mm across flats (DIN 934) |
| 2–3 | ~4 mm countersunk screws (+ wall plugs) | for a wall or fence, *or* |
| 2 | cable ties, up to 5 mm wide | for a pole or railing |
| 1 | USB-C cable, 3–5 mm thick | and a USB power supply (5 V, 1 A is plenty) |
| — | *optional:* 2.4 GHz antenna kit | IPEX (U.FL) to RP-SMA bulkhead pigtail (~15 cm) + RP-SMA antenna, see [External antenna](#external-antenna-optional) |

The case fits the **ESP32-C3 SuperMini Plus** (22.5 × 18 mm). Other boards
need the board settings changed; see [Customising](#customising).

## Printing

- **Material:** ASA is best outdoors (it shrugs off UV). PETG works too.
  **Not PLA:** it softens in summer sun and creeps. Print the grommet in TPU 95A.
- **No supports.** Every STL is already turned the right way up:
  - plate: back face down
  - hood: front face down
  - grommet: both halves standing on their drip lip
  - blanking plug: flat top down
- Layer height 0.2 mm, 3 walls, 25 % infill. Grommet: 100 % infill.
- ASA likes an enclosed printer, and a brim on the hood helps against warping.
- Too tight or too loose? Change `fit` (see [Customising](#customising)) and re-export.

### Two-colour hood (optional)

![Two-colour hood](img/hood_multicolor.png)

With a multi-material printer (AMS or similar) the leaf can have its own colour.
`stl/hood_logo.stl` fills the leaf recess flush, so the front stays flat.

1. Load `hood.stl` and `hood_logo.stl` **together**, in one import (Bambu Studio,
   OrcaSlicer and PrusaSlicer). When asked "load as a single object with multiple
   parts?", say **yes**. The leaf then sits exactly in its recess.
2. Give the hood one filament and the leaf part another.
3. Print as usual. The leaf is only the first 3 layers (0.6 mm), because the hood
   prints front-face down, so the colour changes cost little time and filament.

A light leaf on a dark hood can look a little dim at 0.6 mm. A dark leaf on a
light hood is fine.
- The two big parts take about 2 to 2½ hours each; the small parts a few minutes.

## Assembly

1. **Antenna hole.** Without an external antenna, push the blanking plug into
   the hole on top of the hood from outside until it clicks. With one, see
   [External antenna](#external-antenna-optional).
2. **Nuts.** Drop an M3 nut into each pocket at the bottom of the plate (they
   open toward the front) and push it all the way back.
3. **Mount the plate** upright, the rain lip at the top. It has a tab above
   the lip and one below the bay:
   - *wall or fence:* hold the plate in place and drive countersunk ~4 mm
     screws through the holes in the tabs (one at the top, two at the bottom).
   - *upright pole:* run cable ties around the pole through the narrow slots
     at the left and right ends of each tab.
   - *horizontal railing:* use the pairs of wide slots that sit one above the
     other in each tab, so the ties run up and down around the rail.
4. **Board.** Slide the board into the rails from below, chip side facing
   you and USB-C at the bottom, until it stops.
5. **Cable and grommet.** Plug the USB-C cable into the board. Close the two
   grommet halves around the cable just below the plug and hook the grommet
   onto the tongue at the bottom of the plate. The tongue sits in the
   grommet's groove, between the drip lip below and the flange above.
6. **Hood.** Push the hood straight onto the plate from the front, over the
   rim. The slot in its bottom slides around the grommet's groove, and the
   grommet ends up squeezed between the hood and the tongue.
7. **Screws.** Put two M3 × 12 screws up through the bottom of the hood into
   the nuts. Snug, not tight.
8. **Drip loop.** Let the cable hang down below the case before it goes
   anywhere else, so water drips off at the bottom of the loop instead of
   running along the cable to the grommet.

**Hang it upright only:** antenna hole up, cable down. The rain protection
relies on it. Sideways or lying flat, water can get in.

The board's LED glows faintly through a thin spot in the front. The buttons
aren't reachable, and you won't need them: to recover from a lost WiFi
setting, unplug and replug the power 5 times in a row (see the firmware
README). To reflash, open the case.

## External antenna (optional)

Out of the box the board uses its tiny chip antenna. That is fine for a hub
a few metres from its sensors. For more range (sensors far away, through
walls or outdoors), fit the external antenna.

**Important: the external antenna does nothing until you move one tiny
resistor.** Next to the IPEX socket is a 0 Ω resistor (some boards have a
solder bridge instead). It connects the radio either to the chip antenna or
to the IPEX socket, and as sold it is set to the chip antenna.

```
   chip antenna         IPEX socket
        │                   │
        o──[0Ω]──o     o────┘        as sold: resistor on the chip-antenna pads
             ▲
   move it ──┘ to the IPEX pads:  o     o──[0Ω]──o
```

Desolder it and solder it (or a blob of solder) onto the pads that lead to
the IPEX socket. Check your board's markings or seller page for which pads
those are. It takes half a minute with a fine soldering tip.

Then:

1. Take the blanking plug out (or leave it off).
2. Push the RP-SMA bulkhead up through the hood's top hole, O-ring on the
   outside. Washer and nut go on the inside; tighten with a small spanner.
   Hold the bulkhead still while you screw the antenna on, so the thin coax
   inside doesn't get twisted.
3. Clip the IPEX end onto the board's socket and coil the spare cable in the
   space to the left of the board. That way the hood can come off without
   unplugging the antenna.
4. Screw on the antenna and point it straight up.

## Customising

All the important sizes are settings at the top of `enclosure.scad`. In
OpenSCAD use *Window → Customizer*, then *File → Export* each part with
`part` set to `plate`, `hood`, `grommet` or `blank_plug`.

| Setting | Default | When to change it |
|---|---|---|
| `cable_d` | 4 | your USB-C cable's thickness (3–5 mm) |
| `plug_len` | 30 | room for your USB-C plug's moulded grip: its length or more (24–45 mm). A shorter grip is fine, the cable just runs straight; a longer one needs a bigger value (the case gets taller) |
| `fit` | 0.3 | parts too tight → raise (up to 0.6); rattly → lower (down to 0.15) |
| `grommet_interference` | 0.4 | how hard the grommet is squeezed |
| `glow_spot` | true | thin spot in the front so the LED shows |
| `logo` | true | the leaf on the front |
| `led_off`, `ipex_off`, `chip_off`, `pcb_*` | measured from a photo | **check your board with calipers before the first print**; a board up to 0.3 mm bigger than the defaults still fits |

## For developers

`tools/build.sh` exports the STLs to `stl/`, the pictures to `img/`, and runs
every check. `tools/build.sh --quick` only runs the checks:

- **fit checks** (`checks.scad`):
  - Parts that must not collide really don't: board in its rails, plug,
    hood over plate, antenna bulkhead and cable coil, screw paths, blanking
    plug.
  - The board's whole slide into its rails is clear.
  - The hood really overlaps the rim, at `fit` 0.2, 0.3 and 0.5.
  - The grommet is squeezed by both the hood and the plate, within tight
    limits.
  - A plug grip 2 mm too long still clears the grommet.
  - The antenna hole stays inside what a bulkhead's O-ring covers.
  - No hole leads into the electronics bay.
  - The mounting screws fit, hold, and can be reached with the case closed.
  - The collision checks are re-run at the extremes: a 40 mm grip with a
    5 mm cable, a 3 mm cable, `plug_len` 24, and `fit` 0.15 and 0.6.
  - A misspelled check name fails rather than passing.
- **mesh checks** (`tools/check_mesh.py`): every STL is watertight and has no
  overhang steeper than 45° in its print orientation. The only exceptions are
  flat bridges up to 3 mm wide and recesses within 1 mm of the bed.

It needs OpenSCAD (a 2025+ development snapshot) and `uv`. Set
`OPENSCAD=/path/to/openscad` if it isn't in `/Applications/OpenSCAD.app`.

Licence: Apache-2.0, like PlantHubOS.
