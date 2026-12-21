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
// the grommet is squeezed by the hood slot and the plate tongue
if (check == "grommet_squeeze") intersection() { union() { grommet(0); grommet(1); } union() { hood(); plate(); } }
// the cable still passes the grommet
if (check == "cable_vs_grommet")
  intersection() { translate([cable_x, -10, cable_z]) rotate([-90, 0, 0]) cylinder(d = cable_d - 0.2, h = 30); union() { grommet(0); grommet(1); } }
// the grommet clears the board and the plug grip
if (check == "grommet_vs_board_grip")
  intersection() { union() { grommet(0); grommet(1); } union() { ref_board(); translate([cable_x - plug_w / 2, plug_bottom, cable_z - plug_t / 2]) cube([plug_w, plug_len, plug_t]); } }
if (check == "plug_vs_hood_blank") intersection() { blank_plug(); hood(); }
// the plug's stem fills the hole: what is left is the fit gap plus the flex slit
if (check == "plug_gap")
  difference() {
    intersection() { teardrop_y(sma_hole_d, sma_x, sma_z, sma_pos().y, outer_top(sma_z - 7) + 1, up = -1); hood_envelope(); }
    blank_plug();
  }
