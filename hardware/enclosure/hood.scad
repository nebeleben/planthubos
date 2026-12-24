// Hood: slides onto the plate from the front, over the plate's rim. Its top
// slopes forward to shed rain; the joint gaps open backward or downward.
// Printed front-face down (see enclosure.scad).

hood_h_big = plate_h + 20;   // outline height before the sloped top cut
logo_y = plug_bottom + 17;
logo_depth = 1.0;   // logo recess depth = thickness of the two-colour inlay (5 layers at 0.2: enough for white)
assert(wall - logo_depth >= 1.2, "logo_depth leaves the front wall too thin behind the logo");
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

// PlantHub logo ("sprout hub"): a sprout growing out of the hub. Same numbers
// as website/src/img/logo.svg (a 100 x 100 box, y down); s = height in mm.
function bez2(p0, p1, p2, n = 12) = [for (i = [0:n]) let(t = i / n) pow(1 - t, 2) * p0 + 2 * (1 - t) * t * p1 + t * t * p2];
function bez3(p0, p1, p2, p3, n = 24) =
  [for (i = [0:n]) let(t = i / n) pow(1 - t, 3) * p0 + 3 * pow(1 - t, 2) * t * p1 + 3 * (1 - t) * t * t * p2 + pow(t, 3) * p3];
module rrect(x0, y0, x1, y1, r) { translate([x0 + r, y0 + r]) offset(r = r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]); }
logo_lift = 0;   // how far the leaves sit above the hub, in logo units
module sprout_units(part = "all", lift = logo_lift) {
  L = lift;
  function has(p) = part == "all" || part == p;
  if (has("hub")) difference() { rrect(10, 47, 90, 93, 16); rrect(20, 57, 80, 83, 6); }
  if (has("led")) translate([33, 70]) circle(r = 5.5, $fn = 40);
  if (has("stem")) polygon(concat([[45, 52]], bez2([45, 45 - L], [45, 41 - L], [50, 39 - L]),
                                   bez2([50, 39 - L], [55, 41 - L], [55, 45 - L]), [[55, 52]]));   // tapers into the leaves
  if (has("leaves")) {
    polygon(concat(bez3([50, 42 - L], [38, 43 - L], [20, 36 - L], [15, 15 - L]),
                   bez3([15, 15 - L], [35, 12 - L], [49, 24 - L], [50, 42 - L])));   // left
    polygon(concat(bez3([50, 38 - L], [54, 20 - L], [68, 8 - L], [88, 9 - L]),
                   bez3([88, 9 - L], [88, 30 - L], [70, 41 - L], [50, 38 - L])));    // right
  }
}
// s = height in mm; part = all, hub, led, stem or leaves (for the checks)
module sprout2d(s, part = "all") {
  top = 9 - logo_lift; bottom = 93;
  scale(s / (bottom - top)) scale([1, -1]) translate([-50, -(top + bottom) / 2]) sprout_units(part);
}

// the logo on the hood front, in its final size
logo_h = 16;   // logo height on the hood, mm
module logo2d(part = "all") { sprout2d(logo_h, part); }

// multi-colour version: the logo as its own part, filling the recess flush
module logo_inlay() { translate([0, logo_y, depth - logo_depth]) linear_extrude(logo_depth) logo2d(); }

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
    if (logo) translate([0, logo_y, depth - logo_depth]) linear_extrude(logo_depth + 1) logo2d();
    if (glow_spot) translate([led_pos().x, led_pos().y, inner_front_z - 1]) cylinder(d = 5, h = 1 + wall - 0.6);
  }
}
