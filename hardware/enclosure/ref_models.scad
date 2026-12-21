// Reference models (not printed): board, USB-C plug + cable, RP-SMA bulkhead,
// pigtail coil. Used by checks.scad and the previews.

function board_origin() = [pcb_x0, pcb_y0, pcb_z0];
function led_pos() = [pcb_x0 + led_off[0], pcb_y0 + led_off[1], pcb_z0 + pcb_t + 0.6];
function ipex_pos() = [pcb_x0 + ipex_off[0], pcb_y0 + ipex_off[1], pcb_z0 + pcb_t + 1.2];
function chip_ant_pos() = [pcb_x0 + chip_off[0], pcb_y0 + chip_off[1], pcb_z0 + pcb_t + 0.5];
// SMA axis point on the inside face of the hood's top boss
function sma_pos() = [sma_x, outer_top(sma_z) - boss_t, sma_z];
function coil_center() = [sma_x - 2.5, pcb_y0 + 2, 16];

// the board as separate boxes (so a sweep can hull each one on its own)
module ref_board_part(i) {
  translate(board_origin()) {
    if (i == 0) cube([pcb_w, pcb_h, pcb_t]);
    // component envelope, inset from the castellated edges
    if (i == 1) translate([1.2, 1.2, pcb_t]) cube([pcb_w - 2.4, pcb_h - 2.4, comp_h - 0.3]);
    // USB-C receptacle, overhanging the bottom edge
    if (i == 2) translate([pcb_w / 2 - 4.45, -usbc_overhang, pcb_t]) cube([8.9, 7.3, 3.2]);
  }
}
module ref_board() { for (i = [0:2]) ref_board_part(i); }

module ref_plug() {
  // grip, then cable down through the grommet
  translate([cable_x - plug_w / 2, plug_bottom, cable_z - plug_t / 2])
    cube([plug_w, plug_len, plug_t]);
  translate([cable_x, -20, cable_z]) rotate([-90, 0, 0])
    cylinder(d = cable_d, h = plug_bottom + 20 + eps);
}

module ref_sma() {
  // local Z = model Y after the rotation; p.y is the boss's inside face
  p = sma_pos();
  translate([p.x, 0, p.z]) rotate([-90, 0, 0]) {
    translate([0, 0, p.y - 8.5]) cylinder(d = 6.35, h = 8.5 + boss_t + 2);     // thread
    translate([0, 0, p.y - 0.8]) cylinder(d = 10, h = 0.8);                    // washer
    translate([0, 0, p.y - 3.8]) cylinder(d = 8 / cos(30), h = 3, $fn = 6);    // nut
  }
}

module ref_coil() {
  translate(coil_center()) rotate([0, 90, 0])
    rotate_extrude($fn = 48) translate([(22 - 4) / 2, 0]) circle(d = 4, $fn = 24);
}

module all_refs() {
  color("green") ref_board();
  color("dimgray") ref_plug();
  color("gold") ref_sma();
  color("black") ref_coil();
}

// M3 nuts (5.5 AF x 2.4) where the plate's pockets hold them
function nut_y0() = bottom_t + fit + 3;
module ref_nuts() {
  for (x = screw_xs) translate([x, nut_y0() + 0.1, screw_z]) rotate([-90, 0, 0])
    cylinder(d = 5.5 / cos(30), h = 2.4, $fn = 6);
}
