// Split TPU grommet: lay the cable into both halves, push the grommet into the
// hood's slot; the plate's tongue squeezes it when the hood goes on.
// Printed as two halves standing on the drip lip (the cable channel then
// needs no bridge); the inside flange's underside is a 50 deg cone so it prints.

flange_r = Rg + 1.2;
flange_t = 1.5;

// one turned profile (radius, height) so no stacked parts leave slivers
module grommet_body() {
  ri = Rg + grommet_interference;
  cone_h = (flange_r - ri) * tan(50);
  translate([cable_x, 0, cable_z]) rotate([-90, 0, 0])   // local Z = model Y
    rotate_extrude() polygon([
      [cable_d / 2, -flange_t], [flange_r, -flange_t], [flange_r, 0],     // drip lip below the hood
      [ri, 0], [ri, bottom_t],                                            // squeezed in the slot
      [flange_r, bottom_t + cone_h], [flange_r, bottom_t + cone_h + flange_t],  // inside flange, cone underneath
      [cable_d / 2, bottom_t + cone_h + flange_t]]);
}

// half 0 = back (toward the wall), half 1 = front; split through the cable axis
module grommet(half = 0) {
  intersection() {
    grommet_body();
    translate([-100, -100, half == 0 ? cable_z - 100 : cable_z]) cube([200, 200, 100]);
  }
}

module grommet_print() {
  // stand each half on its drip lip (model Y becomes print Z)
  for (h = [0, 1]) translate([(h == 0 ? 1 : -1) * (flange_r + 2), 0, flange_t])
    rotate([90, 0, 0]) translate([-cable_x, 0, -cable_z]) grommet(h);
}
