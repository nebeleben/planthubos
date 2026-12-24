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
// the hood walls really overlap the rim (labyrinth): grow the rim outward by
// fit + 0.1 and it must meet the hood walls all round, over the overlap depth
if (check == "hood_overlaps_rim") intersection() { rim(grow = fit + 0.1); hood(); }
// the grommet is squeezed by the hood slot and by the plate tongue, separately
// (tight bounds: a flange colliding with the rim would push them out of range)
if (check == "grommet_squeeze_hood") intersection() { union() { grommet(0); grommet(1); } hood(); }
if (check == "grommet_squeeze_plate") intersection() { union() { grommet(0); grommet(1); } plate(); }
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
// the board slides into its rails from below: its whole path (from fully below
// the rails up to its seat) must be clear of the plate
if (check == "board_insert_path")
  intersection() { for (i = [0:2]) hull() { ref_board_part(i); translate([0, -(pcb_h + usbc_overhang + 0.5), 0]) ref_board_part(i); } plate(); }
// slack: a plug grip 2 mm longer than plug_len still clears the grommet
if (check == "grip_slack")
  intersection() { union() { grommet(0); grommet(1); } translate([cable_x - plug_w / 2, plug_bottom - 2, cable_z - plug_t / 2]) cube([plug_w, plug_len + 2, plug_t]); }
// the antenna hole stays inside what a bulkhead O-ring/flange covers (r 3.9)
if (check == "sma_seal")
  translate([sma_x, 0, sma_z]) rotate([-90, 0, 0]) difference() {
    // the hole as it is in the hood, around the axis, through the boss
    intersection() {
      translate([-sma_x, sma_z, 0]) rotate([90, 0, 0]) difference() { hood_envelope(); hood(); }
      translate([0, 0, sma_pos().y + 0.2]) cylinder(r = 6.5, h = boss_t - 0.6);   // inside the 14 mm boss
    }
    translate([0, 0, sma_pos().y - 1]) cylinder(r = 3.9, h = boss_t + 2);
  }
// no hole in the back panel opens into the electronics bay
if (check == "bay_sealed")
  difference() { translate([0, 0, 0.05]) linear_extrude(back_t - 0.1) offset(delta = -rim_t) rim_outer2d(); plate(); }
// mounting screws (4 mm) pass through their holes...
if (check == "mount_screw_fits")
  intersection() { for (p = mount_screws()) translate([p.x, p.y, -10]) cylinder(d = 4, h = back_t + 11); plate(); }
// ...and their heads (8 mm) can't: pushed 2 mm into the countersink they hit the tab
if (check == "mount_screw_holds")
  intersection() { for (p = mount_screws()) translate([p.x, p.y, back_t - 2]) cylinder(d = 8, h = 2); plate(); }
// a screwdriver (6 mm) reaches every mounting screw from the front with the case closed
if (check == "mount_screws_reachable")
  intersection() { for (p = mount_screws()) translate([p.x, p.y, back_t + 0.05]) cylinder(d = 6, h = 80); union() { plate(); hood(); } }
// multi-colour hood: the logo inlay never overlaps the hood...
if (check == "logo_inlay_vs_hood")
  intersection() { hood(); logo_inlay(); }
// ...and together they fill the front face completely (no gap, flush)
if (check == "logo_filled")
  intersection() {
    // around the logo only (the LED glow spot is a deliberate thin spot elsewhere)
    translate([0, logo_y, depth - logo_depth + 0.05]) cylinder(r = 12, h = logo_depth - 0.1);
    difference() { hood_envelope(); hood(); logo_inlay(); }
  }
// the logo prints cleanly: no line under ~0.9 mm (2 extrusion lines; opening =
// shrink then grow removes what is too thin), and at least 0.9 mm between the
// leaves and the hub and between the LED and the hub (grown by 0.45 mm each,
// they must not touch).
if (check == "logo_min_width")
  linear_extrude(1) difference() { logo2d(); offset(delta = 0.45) offset(delta = -0.45) logo2d(); }
if (check == "logo_leaf_clearance")
  linear_extrude(1) intersection() { offset(r = 0.45) logo2d("leaves"); offset(r = 0.45) logo2d("hub"); }
if (check == "logo_led_clearance")
  linear_extrude(1) intersection() { offset(r = 0.45) logo2d("led"); offset(r = 0.45) logo2d("hub"); }
// the inlay is thick enough (1.0 mm, 5 layers) for a white logo to cover a dark hood
if (check == "logo_opaque")
  intersection() { logo_inlay(); translate([-W, -1, depth - 1.0]) cube([2 * W, 200, 0.05]); }
