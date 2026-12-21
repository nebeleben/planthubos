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
condensation.

## What you need

| Qty | Part | Notes |
|---|---|---|
| 1 | `stl/plate.stl` | base plate, ASA or PETG |
| 1 | `stl/hood.stl` | hood, ASA or PETG |
| 1 | `stl/grommet.stl` | two halves, **TPU 95A** |
| 1 | `stl/blank_plug.stl` | closes the antenna hole; TPU or ASA/PETG |
| 2 | M3 × 12 screws | cap head (ISO 4762) or pan head, head up to 5.6 mm wide |
| 2 | M3 hex nuts | 5.5 mm across flats (DIN 934) |
| 2 | ~4 mm countersunk screws + wall plugs | for wall/fence mounting, *or* |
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
- The two big parts take about 2 to 2½ hours each; the small parts a few minutes.

## Assembly

1. **Antenna hole.** Without an external antenna, push the blanking plug into
   the hole on top of the hood from outside until it clicks. With one, see
   [External antenna](#external-antenna-optional).
2. **Nuts.** Drop an M3 nut into each pocket at the bottom of the plate (they
   open toward the front).
3. **Mount the plate**, upright with the rain lip at the top:
   - *wall or fence:* put two countersunk screws into the wall 43.5 mm apart,
     one above the other (at default settings; a longer `plug_len` moves the
     upper keyhole up). Hang the plate on them through the big round holes
     and let it slide down onto the slots.
   - *upright pole:* run cable ties through the narrow upright slots, one
     left and one right of centre, around the pole.
   - *horizontal railing:* use the wide slots that sit one above the other,
     so the ties run up and down around the rail.
4. **Board.** Slide the board into the rails from below, chip side facing
   you and USB-C at the bottom, until it stops.
5. **Cable.** Plug the USB-C cable into the board. Lay the cable into the
   channel of both grommet halves and close them around it. Push the grommet
   into the slot at the back of the hood's bottom: drip lip outside, flange
   inside.
6. **Hood.** Push the hood straight onto the plate from the front, over the
   rim. The plate's tongue closes the grommet slot and squeezes the grommet.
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
| `plug_len` | 30 | length of your USB-C plug's moulded grip (20–45 mm); longer makes the case taller |
| `fit` | 0.3 | parts too tight → raise (up to 0.6); rattly → lower (down to 0.15) |
| `grommet_interference` | 0.4 | how hard the grommet is squeezed |
| `glow_spot` | true | thin spot in the front so the LED shows |
| `logo` | true | the leaf on the front |
| `led_off`, `ipex_off`, `chip_off`, `pcb_*` | measured from a photo | **check your board with calipers before the first print**; a board up to 0.3 mm bigger than the defaults still fits |

## For developers

`tools/build.sh` exports the STLs to `stl/`, the pictures to `img/`, and runs
every check. `tools/build.sh --quick` only runs the checks:

- **fit checks** (`checks.scad`): parts that must not collide really don't.
  That covers board in rails, hood over plate (at `fit` 0.2, 0.3 and 0.5),
  plug, antenna bulkhead and coil, screw paths, grommet squeeze and the
  blanking plug. All of them are re-run at the extreme cable sizes.
- **mesh checks** (`tools/check_mesh.py`): every STL is watertight and has no
  overhang steeper than 45° in its print orientation.

It needs OpenSCAD (a 2025+ development snapshot) and `uv`. Set
`OPENSCAD=/path/to/openscad` if it isn't in `/Applications/OpenSCAD.app`.

Licence: Apache-2.0, like PlantHubOS.
