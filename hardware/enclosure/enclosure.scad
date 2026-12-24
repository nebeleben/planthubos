// PlantHub outdoor enclosure for the ESP32-C3 SuperMini Plus hub.
// Hood over a base plate, split TPU grommet, optional RP-SMA antenna.
// Units: mm. Assembled coordinates: origin at the back face of the plate,
// bottom centre; X right, Y up, Z out of the wall toward the hood front.
// Licence: Apache-2.0 (same as PlantHubOS).

/* [Part] */
// What to render: a printable part (in print orientation) or a preview
part = "assembly"; // [assembly, exploded, plate, hood, hood_logo, hood_multicolor, grommet, blank_plug, refs, none]

/* [Fit] */
// Clearance between sliding parts; raise for a loose/over-extruding printer
fit = 0.3; // [0.15:0.05:0.6]

/* [Cable] */
// Diameter of your USB-C cable
cable_d = 4; // [3:0.1:5]
// Room for the USB-C plug's moulded grip: your grip's length or more
// (a shorter grip just leaves straight cable; below 24 the board can't slide in)
plug_len = 30; // [24:1:45]
plug_w = 12.4;
plug_t = 6.5;
// How much the TPU grommet is squeezed (per side)
grommet_interference = 0.4; // [0.2:0.05:0.6]

/* [Options] */
// Thin spot in the hood front so the board LED glows through
glow_spot = true;
// Recessed PlantHub logo (sprout hub) on the hood front
logo = true;

/* [Shell] */
W = 46;            // outside width
depth = 30;        // outside depth (wall to hood front)
wall = 2.2;        // hood side/top/front walls
bottom_t = 4;      // hood bottom wall (takes screws + grommet)
back_t = 4;        // plate back panel
overlap = 6;       // how far the hood slides over the plate rim
joint_gap = 0.5;   // gap between hood back edge and back panel
rim_t = 2;         // plate rim thickness
slope = 3;         // hood top slopes forward (deg), sheds rain
lip_h = 3.5;       // plate rain lip height above the hood (not = corner_r: avoids slivers)
wedge_h = 3;       // the lip's top slopes forward over this height, so rain runs off
tab_h = 12;        // mounting tabs below the hood and above the lip
lip_d = 5.5;       // rain lip reach from the back panel
corner_r = 3;      // outline corner radius
chamfer = 1;       // front edge chamfer

/* [Board: check with calipers] */
pcb_w = 18.0;
pcb_h = 22.52;
pcb_t = 1.0;
comp_h = 3.5;          // tallest part on the front (USB-C)
usbc_overhang = 1.0;   // USB-C receptacle sticks out below the PCB edge
usbc_axis_h = 1.6;     // USB-C centre above the PCB front face
// Feature positions, front view, USB-C end down, from the PCB lower-left corner
led_off = [3.5, 13.9];
ipex_off = [4.0, 20.3];
chip_off = [10.9, 21.1];
board_x = 0;           // board centre X: centred, so it slides in between the screw blocks
pcb_standoff = 5;      // PCB back face in front of the back panel
plug_bottom = 10;      // Y of the plug grip's lower end (3.5 mm of straight cable above the grommet)
head_room = 13.5;      // inside height above the PCB top

/* [Antenna] */
sma_x = -12;
sma_z = 18;
sma_hole_d = 6.5;
boss_t = 3.5;

/* [Hidden] */
$fn = 64;
eps = 0.01;

// ---------- derived ----------
pcb_z0 = back_t + pcb_standoff;                 // PCB back face
pcb_y0 = plug_bottom + plug_len + usbc_overhang;  // PCB bottom edge
pcb_x0 = board_x - pcb_w / 2;                   // PCB left edge
cable_x = board_x;
cable_z = pcb_z0 + pcb_t + usbc_axis_h;
hood_z0 = back_t + joint_gap;                   // hood back edge
inner_front_z = depth - wall;
inner_top_back = pcb_y0 + pcb_h + head_room;
function inner_top(z) = inner_top_back - (z - hood_z0) * tan(slope);
function outer_top(z) = inner_top(z) + wall / cos(slope);
lip_y0 = outer_top(hood_z0) + fit;               // underside of the rain lip
plate_h = lip_y0 + lip_h + wedge_h + tab_h;      // top of the upper mounting tab
Rg = cable_d / 2 + 2.5;                         // grommet seat radius
screw_xs = [-(W / 2 - 9), W / 2 - 9];
screw_z = back_t + 5.5;   // counterbore teardrop stays clear of the hood back edge
rim_front_z = hood_z0 + overlap;
rim_top_y = inner_top(rim_front_z) - fit;

assert(cable_d >= 3 && cable_d <= 5, "cable_d must be 3..5 mm");
assert(fit >= 0.15 && fit <= 0.6, "fit must be 0.15..0.6 mm");
assert(plug_len >= 24 && plug_len <= 45, "plug_len must be 24..45 mm (a shorter grip is fine with 24)");

// ---------- shared helpers ----------
// rounded-rectangle outline of plate and hood, bottom at y = 0
module outline2d(h) { translate([-W / 2, 0]) offset(r = corner_r) offset(delta = -corner_r) square([W, h]); }
// teardrop, point toward +Y: prints a horizontal hole without supports
// (sides at 50 deg from horizontal, so they stay clear of the 45 deg limit)
td_a = 50;
// cap: cut the point flat this far from the centre (a short bridge; keeps a
// sealing face such as an O-ring able to cover the whole hole)
module teardrop2d(d, cap = 0) {
  r = d / 2;
  intersection() {
    hull() { circle(r); polygon([[-r * sin(td_a), r * cos(td_a)], [0, r / cos(td_a)], [r * sin(td_a), r * cos(td_a)]]); }
    if (cap > 0) translate([-d, -d]) square([2 * d, d + cap]);
  }
}
// hole along Y from y0 to y1 at (x, z); point toward model +Z (up = 1) or -Z (up = -1)
module teardrop_y(d, x, z, y0, y1, up = 1, cap = 0) {
  translate([x, y1, z]) rotate([90, 0, 0]) linear_extrude(y1 - y0) rotate(up > 0 ? 0 : 180) teardrop2d(d, cap);
}

include <ref_models.scad>
include <plate.scad>
include <hood.scad>
include <grommet.scad>
include <blank_plug.scad>

module assembly(explode = 0) {
  color("#d9dcd6") plate();
  color("green") ref_board();
  color("dimgray") ref_plug();
  translate([0, -explode * 0.3, explode * 0.4]) color("#f08a24") { grommet(0); grommet(1); }
  translate([0, 0, explode]) {
    color("#eef0ec") hood();
    translate([0, explode * 0.4, 0]) color("#3a3d3a") blank_plug();
  }
}

if (part == "refs") all_refs();
// previews stand upright: model Y up, hood front toward the viewer (-Y)
if (part == "assembly") rotate([90, 0, 0]) assembly();
if (part == "exploded") rotate([90, 0, 0]) assembly(40);
if (part == "plate") plate();
// hood prints front-face down
if (part == "hood") translate([0, 0, depth]) rotate([0, 180, 0]) hood();
// multi-colour: hood_logo is placed exactly where it sits in hood.stl, so the
// two load as one object with two parts; hood_multicolor is an upright preview
if (part == "hood_logo") { assert(logo, "hood_logo needs logo = true"); translate([0, 0, depth]) rotate([0, 180, 0]) logo_inlay(); }
if (part == "hood_multicolor") rotate([90, 0, 0]) { color("#e8e8e2") hood(); color("#3a8a3a") logo_inlay(); }
if (part == "grommet") grommet_print();
if (part == "blank_plug") blank_plug_print();
