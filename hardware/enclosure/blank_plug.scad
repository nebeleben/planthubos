// Blanking plug for the RP-SMA hole when no external antenna is fitted.
// Push in from outside; the slit barbs catch under the boss. TPU or the case
// material. Printed flange (top) down.

plug_flange_r = 6;
plug_flange_t = 1.5;
barb = 0.6;

module blank_plug() {
  p = sma_pos();
  rs = sma_hole_d / 2 - fit / 2;
  ytop = outer_top(sma_z - plug_flange_r) + plug_flange_t;   // flat top above the roof's highest point
  yb = p.y - 0.1 - (barb + 0.1) * tan(50) - 1.2;                     // lowest point of the barbs
  difference() {
    union() {
      // flange: underside follows the sloped roof, top is flat
      difference() {
        translate([sma_x, 0, sma_z]) rotate([-90, 0, 0]) translate([0, 0, outer_top(sma_z + plug_flange_r) - 1]) cylinder(r = plug_flange_r, h = ytop - outer_top(sma_z + plug_flange_r) + 1);
        below_slope(outer_top(hood_z0) + 0.05);
      }
      // stem: the hole's teardrop, fit/2 smaller
      along_y(p.y - 0.15, ytop - 0.5) translate([sma_x, sma_z]) offset(delta = -fit / 2) sma_hole_profile();
      // barbs: lead-in cone, then 50 deg retention cone, then the core, as one turned
      // profile; it starts 0.1 inside the stem so no facet pokes out at the joint
      translate([sma_x, yb, sma_z]) rotate([-90, 0, 0]) rotate_extrude() polygon([
        [0, 0], [rs - 0.1, 0], [rs + barb, 1.2], [rs - 0.1, 1.2 + (barb + 0.1) * tan(50)],
        [rs - 0.1, p.y - yb], [0, p.y - yb]]);
    }
    // slit so the barbs flex
    translate([sma_x - 0.6, yb - 1, sma_z - 10]) cube([1.2, p.y - yb + 1 + 1.5, 20]);
  }
}

module blank_plug_print() {
  ytop = outer_top(sma_z - plug_flange_r) + plug_flange_t;
  translate([0, 0, ytop]) rotate([-90, 0, 0]) translate([-sma_x, 0, -sma_z]) blank_plug();
}
