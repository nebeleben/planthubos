// Base plate: screwed or tied in place; carries the board. The hood slides
// over its rim from the front. Printed back-down (as modelled).

grip = 0.8;            // how far the rails reach over the PCB edges
rail_w = 2.5;
block_h = 12;          // screw/nut ledge height

function screw_pos(i) = [screw_xs[i], screw_z];
function grommet_axis() = [cable_x, cable_z];
function plate_rim() = [W - 2 * (wall + fit), rim_top_y - (bottom_t + fit), rim_front_z - back_t];
function nut_ledge_y() = bottom_t + fit + block_h;

module rim_outer2d() {
  intersection() {
    offset(r = -(wall + fit)) outline2d(plate_h + 20);
    // bottom 0.02 above the screw blocks' bottom: coplanar faces there leave slivers
    translate([-W, bottom_t + fit + 0.02]) square([2 * W, rim_top_y - bottom_t - fit - 0.02]);
  }
}

// grow > 0 is for the overlap check only: the rim widened outward
module rim(grow = 0) {
  difference() {
    translate([0, 0, back_t - eps]) linear_extrude(rim_front_z - back_t + eps)
      difference() { offset(delta = grow) rim_outer2d(); offset(delta = -rim_t) rim_outer2d(); }
    // gap for the grommet's top flange
    translate([cable_x, -1, cable_z]) rotate([-90, 0, 0])
      cylinder(r = Rg + 1.2 + fit, h = bottom_t + fit + rim_t + 1.5);
  }
}

module screw_blocks() {
  for (x = screw_xs) translate([x - 4.5, bottom_t + fit, back_t - eps]) cube([9, block_h, 10 + eps]);
}

// cut from the whole plate (the rim's bottom bar runs through the blocks)
module screw_cuts() {
  for (x = screw_xs) {
    teardrop_y(3.4, x, screw_z, bottom_t, nut_ledge_y() + 1, up = 1);
    // nut pocket, open to the front so the nut drops in before the hood goes on
    hull() for (dz = [0, 10]) translate([x, nut_y0(), screw_z + dz]) rotate([-90, 0, 0])
      cylinder(d = 5.8 / cos(30), h = 2.6, $fn = 6);
  }
}

// closes the hood's grommet slot from behind and squeezes the grommet
module tongue() {
  difference() {
    translate([cable_x - Rg + fit, 0, back_t - eps]) cube([2 * (Rg - fit), bottom_t, cable_z - back_t + eps]);
    translate([cable_x, -1, cable_z]) rotate([-90, 0, 0]) cylinder(r = Rg, h = bottom_t + 2);
  }
}

// left rail cross-section in (x, z); the lip's underside is sloped 50 deg so it prints
module rail2d() {
  xe = pcb_x0; zl = pcb_z0 + pcb_t + fit; rise = (grip + fit) * tan(50); zt = zl + rise + 0.8;
  polygon([[xe - fit - rail_w, back_t - eps], [xe + grip, back_t - eps], [xe + grip, pcb_z0 - fit],
           [xe - fit, pcb_z0 - fit], [xe - fit, zl], [xe + grip, zl + rise], [xe + grip, zt], [xe - fit - rail_w, zt]]);
}
function rail_top_z() = pcb_z0 + pcb_t + fit + (grip + fit) * tan(50) + 0.8;

// extrude a 2D (x, z) shape along Y from y0 to y1
module along_y(y0, y1) { translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(y1 - y0) children(); }

module board_rails() {
  ytop = pcb_y0 + pcb_h + fit;
  for (m = [0, 1]) translate([board_x, 0, 0]) mirror([m, 0, 0]) translate([-board_x, 0, 0]) {
    along_y(pcb_y0, ytop) rail2d();
    // top stop: pushing the plug in cannot shove the board up
    // (bigger than the rail on every side, bottom sunk into the panel: no coinciding faces)
    along_y(ytop - eps, ytop + 2) translate([pcb_x0 - fit - rail_w - 0.05, back_t - 0.5]) square([rail_w + fit + grip + 0.1, rail_top_z() - back_t + 0.55]);
  }
}

// Mounting lives on two tabs outside the sealed bay: one below the hood, one
// above the rain lip. Countersunk ~4 mm screws, driven from the front.
function mount_screws() = [[0, lip_y0 + lip_h + wedge_h + tab_h / 2], [-14, -tab_h / 2], [14, -tab_h / 2]];

module mount_cuts() {
  for (p = mount_screws()) translate([p.x, p.y, 0]) {
    translate([0, 0, -1]) cylinder(d = 4.5, h = back_t + 2);
    translate([0, 0, back_t - 2.25]) cylinder(d1 = 4.5, d2 = 9, h = 2.25 + eps);   // 90 deg countersink
  }
  // cable ties: around an upright pole (ties run left-right, slots at the sides)...
  for (y = [-tab_h / 2, mount_screws()[0].y], x = [-19, 19]) translate([x - 1.1, y - 2.75, -1]) cube([2.2, 5.5, back_t + 2]);
  // ...or around a horizontal railing (ties run up-down through slot pairs)
  for (x = [-6, 6]) for (y = [-2.5, -tab_h + 2.5]) translate([x - 2.75, y - 1.1, -1]) cube([5.5, 2.2, back_t + 2]);
  for (x = [-10, 10]) for (y = [mount_screws()[0].y - 3.5, mount_screws()[0].y + 3.5]) translate([x - 2.75, y - 1.1, -1]) cube([5.5, 2.2, back_t + 2]);
}

// back panel with both tabs and the rain lip in one piece: the lip reaches
// forward over the hood's top back edge, and its top slopes so rain runs off
module back_panel() {
  ylt = lip_y0 + lip_h;
  difference() {
    translate([0, -tab_h, 0]) linear_extrude(back_t + lip_d) outline2d(plate_h + tab_h);
    translate([-W, -tab_h - 1, back_t]) cube([2 * W, lip_y0 + tab_h + 1, lip_d + 1]);
    // above the lip: everything in front of the panel, behind the sloped top
    translate([-W, 0, 0]) rotate([90, 0, 90]) linear_extrude(2 * W)
      polygon([[ylt, back_t + lip_d], [ylt + wedge_h, back_t], [plate_h + 1, back_t], [plate_h + 1, back_t + lip_d + 1], [ylt, back_t + lip_d + 1]]);
    mount_cuts();
  }
}

module plate() {
  difference() {
    union() {
      back_panel();
      rim();
      screw_blocks();
      tongue();
      board_rails();
    }
    screw_cuts();
  }
}
