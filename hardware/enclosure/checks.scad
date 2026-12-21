// Fit checks: each check renders something that must be empty (no collision)
// or, for the overlap checks, non-empty within a volume range (see tools/build.sh).
include <enclosure.scad>
part = "none";
check = "";

if (check == "board_vs_plate") intersection() { ref_board(); plate(); }
// a real board up to 0.3 mm bigger in every dimension must still fit
if (check == "board_shifted_vs_plate")
  intersection() { minkowski() { ref_board(); cube(0.3, center = true); } plate(); }
if (check == "plug_vs_plate") intersection() { ref_plug(); plate(); }
// an M3 nut (5.5 AF x 2.4) at each screw position must fit its pocket
if (check == "nut_in_pocket") intersection() { ref_nuts(); plate(); }
if (check == "hood_vs_plate") intersection() { hood(); plate(); }
if (check == "hood_vs_board") intersection() { hood(); ref_board(); }
if (check == "plug_vs_hood") intersection() { hood(); ref_plug(); }
if (check == "sma_vs_plate_board") intersection() { ref_sma(); union() { plate(); ref_board(); } }
if (check == "coil_vs_plate_board") intersection() { ref_coil(); union() { plate(); ref_board(); } }
if (check == "coil_vs_hood") intersection() { ref_coil(); hood(); }
// M3x12 from the counterbore up: the holes must be clear all the way
if (check == "screw_path")
  intersection() { for (x = screw_xs) translate([x, 2, screw_z]) rotate([-90, 0, 0]) cylinder(d = 3.0, h = 12); union() { hood(); plate(); } }
// the hood walls must still overlap the plate rim (labyrinth) on a loose printer
if (check == "hood_overlaps_rim") intersection() { rim(); hood_envelope(); }
