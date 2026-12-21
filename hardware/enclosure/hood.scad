// Hood: slides onto the plate from the front, over the plate's rim. Its top
// slopes forward to shed rain; the joint gaps open backward or downward.
// Printed front-face down (see enclosure.scad).

hood_h_big = plate_h + 20;   // outline height before the sloped top cut
logo_y = plug_bottom + 17;
logo_depth = 1.0;   // leaf recess depth = thickness of the two-colour inlay (5 layers at 0.2: enough for white)
assert(wall - logo_depth >= 1.2, "logo_depth leaves the front wall too thin behind the leaf");
drain_pos = [-8, 22];        // [x, z] of the drain hole in the bottom wall

assert(norm(sma_pos() - chip_ant_pos()) >= 10 + 8 / cos(30) / 2,
       "antenna socket too close to the board's chip antenna");

// point cut flat 0.3 mm above the circle so the bulkhead's O-ring covers the whole hole
sma_cap = sma_hole_d / 2 + 0.3;
module sma_hole_profile() { rotate(180) teardrop2d(sma_hole_d, sma_cap); }   // (x, z) frame, point toward -Z
function grommet_slot() = [2 * Rg, cable_z + Rg - hood_z0];

// half-space below the sloped plane through y0 at the hood's back edge
module below_slope(y0) {
  translate([0, y0, hood_z0]) rotate([slope, 0, 0]) translate([-500, -1000, -500]) cube(1000);
}

// solid outer envelope of the hood (front edge chamfered)
module hood_envelope() {
  intersection() {
    hull() {
      translate([0, 0, hood_z0]) linear_extrude(depth - hood_z0 - chamfer) outline2d(hood_h_big);
      translate([0, 0, depth - chamfer]) linear_extrude(chamfer) offset(delta = -chamfer * 0.8) outline2d(hood_h_big);
    }
    below_slope(outer_top(hood_z0));
  }
}

module hood_cavity() {
  intersection() {
    translate([0, 0, hood_z0 - 1]) linear_extrude(inner_front_z - hood_z0 + 1)
      intersection() {
        offset(r = -wall) outline2d(hood_h_big);
        translate([-W, bottom_t]) square([2 * W, hood_h_big]);
      }
    below_slope(inner_top_back);
  }
}

// solid block under the top for the RP-SMA, grown from the front wall so it prints
module sma_boss() {
  intersection() {
    hood_cavity();
    translate([sma_x - 7, sma_pos().y, sma_z - 7]) cube([14, 50, 50]);
  }
}

module leaf2d(s) {
  rotate(-30) {
    difference() {
      intersection() { translate([-0.35 * s, 0]) circle(r = 0.6 * s); translate([0.35 * s, 0]) circle(r = 0.6 * s); }
      translate([-0.04 * s, -0.42 * s]) square([0.08 * s, 0.84 * s]);   // midrib stays raised
    }
    translate([-0.04 * s, -0.66 * s]) square([0.08 * s, 0.2 * s]);       // stem
  }
}

// multi-colour version: the leaf as its own part, filling the recess flush
module logo_inlay() { translate([0, logo_y, depth - logo_depth]) linear_extrude(logo_depth) leaf2d(16); }

module hood() {
  difference() {
    union() {
      difference() { hood_envelope(); hood_cavity(); }
      sma_boss();
    }
    // RP-SMA bulkhead (closed by the blanking plug when no antenna is fitted)
    teardrop_y(sma_hole_d, sma_x, sma_z, sma_pos().y - 1, outer_top(sma_z - 7) + 1, up = -1, cap = sma_cap);
    // screws from below, heads in counterbores
    for (x = screw_xs) {
      teardrop_y(3.4, x, screw_z, -1, bottom_t + 1, up = -1);
      teardrop_y(6, x, screw_z, -1, 2, up = -1);
    }
    teardrop_y(2.5, drain_pos[0], drain_pos[1], -1, bottom_t + 1, up = -1);
    // grommet slot, open to the back; the plate's tongue closes it
    along_y(-1, bottom_t + eps) hull() {
      translate([cable_x, cable_z]) circle(r = Rg);
      translate([cable_x - Rg, hood_z0 - 1]) square([2 * Rg, cable_z - hood_z0 + 1]);
    }
    if (logo) translate([0, logo_y, depth - logo_depth]) linear_extrude(logo_depth + 1) leaf2d(16);
    if (glow_spot) translate([led_pos().x, led_pos().y, inner_front_z - 1]) cylinder(d = 5, h = 1 + wall - 0.6);
  }
}
