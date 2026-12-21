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
