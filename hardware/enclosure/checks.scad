// Fit checks: each check renders something that must be empty (no collision)
// or, for the overlap checks, non-empty within a volume range (see tools/build.sh).
include <enclosure.scad>
part = "none";
check = "";

if (check == "board_vs_plate") intersection() { ref_board(); plate(); }
