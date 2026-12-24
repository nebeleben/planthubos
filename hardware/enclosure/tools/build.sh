#!/usr/bin/env bash
# Build and check the PlantHub enclosure.
#   tools/build.sh --quick   run fit checks + mesh checks (STLs to a temp dir)
#   tools/build.sh           also export stl/ and img/ in the repo
set -u
cd "$(dirname "$0")/.."
OPENSCAD=${OPENSCAD:-/Applications/OpenSCAD.app/Contents/MacOS/OpenSCAD}
UV=${UV:-$HOME/.local/bin/uv}
PY=("$UV" run -q --with trimesh --with numpy --with manifold3d --with scipy --with networkx python3)
QUICK=0; [ "${1:-}" = "--quick" ] && QUICK=1
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
FAIL=0; N=0

scad() { "$OPENSCAD" --backend=Manifold "$@"; }

# check <name> <expect> [-D ...]   expect: empty | nonempty:<minvol>:<maxvol>
#   | under:<maxvol> (empty, or only zero-thickness shared faces: parts meant to touch)
check() {
  local name=$1 expect=$2; shift 2
  local tag="$name${*:+ ($*)}" out="$TMP/check.stl" log="$TMP/check.log"
  N=$((N+1)); rm -f "$out"
  if ! grep -q "check == \"$name\"" checks.scad; then echo "FAIL $tag: no such check in checks.scad"; FAIL=$((FAIL+1)); return; fi
  scad -o "$out" -D "check=\"$name\"" "$@" checks.scad >"$log" 2>&1
  if grep -qE "^(ERROR|WARNING): .*(Ignoring unknown|unknown module|unknown function|Assertion|undefined)" "$log" \
     || grep -q "Parser error" "$log"; then
    echo "FAIL $tag: $(grep -m1 -E 'ERROR|WARNING' "$log")"; FAIL=$((FAIL+1)); return
  fi
  local empty=0; grep -q "Current top level object is empty" "$log" && empty=1
  if [ "${expect%%:*}" = under ]; then
    local v=0; [ $empty = 0 ] && v=$("${PY[@]}" tools/check_mesh.py "$out" --volume 2>/dev/null)
    if awk -v v="$v" -v hi="${expect#under:}" 'BEGIN{exit !(v<=hi)}'; then echo "PASS $tag: ${v} mm^3 <= ${expect#under:}"
    else echo "FAIL $tag: $v mm^3 > ${expect#under:}"; FAIL=$((FAIL+1)); fi
  elif [ "$expect" = empty ]; then
    if [ $empty = 1 ]; then echo "PASS $tag: no collision"
    else echo "FAIL $tag: collision, $("${PY[@]}" tools/check_mesh.py "$out" --volume) mm^3"; FAIL=$((FAIL+1)); fi
  else
    local lo hi v; IFS=: read -r _ lo hi <<<"$expect"
    if [ $empty = 1 ] || [ ! -f "$out" ]; then echo "FAIL $tag: expected overlap, got none"; FAIL=$((FAIL+1)); return; fi
    v=$("${PY[@]}" tools/check_mesh.py "$out" --volume)
    if awk -v v="$v" -v lo="$lo" -v hi="$hi" 'BEGIN{exit !(v>=lo && v<=hi)}'; then echo "PASS $tag: overlap $v mm^3 in [$lo, $hi]"
    else echo "FAIL $tag: overlap $v mm^3 not in [$lo, $hi]"; FAIL=$((FAIL+1)); fi
  fi
}

# part_stl <part> <outdir>: export one part in print orientation and mesh-check it
part_stl() {
  local p=$1 dir=$2; N=$((N+1))
  if ! scad -o "$dir/$p.stl" -D "part=\"$p\"" enclosure.scad >"$TMP/$p.log" 2>&1; then
    echo "FAIL $p.stl: $(grep -m1 -E 'ERROR|WARNING' "$TMP/$p.log")"; FAIL=$((FAIL+1)); return
  fi
  "${PY[@]}" tools/check_mesh.py "$dir/$p.stl" || FAIL=$((FAIL+1))
}

# ---- checks (added task by task) ----
check board_vs_plate empty
check board_shifted_vs_plate empty
for L in 24 30 45; do check board_insert_path empty -D plug_len=$L; done
check plug_vs_plate empty
check nut_in_pocket empty
check bay_sealed empty
check mount_screw_fits empty
check mount_screw_holds nonempty:10:1000
check mount_screws_reachable empty
check hood_vs_plate empty
check hood_vs_plate empty -D fit=0.2
check hood_vs_plate empty -D fit=0.5
check hood_vs_board empty
check plug_vs_hood empty
check sma_vs_plate_board empty
check coil_vs_plate_board empty
check coil_vs_hood empty
check screw_path empty
for F in 0.2 0.3 0.5; do check hood_overlaps_rim nonempty:80:200 -D fit=$F; done
check grommet_squeeze_hood nonempty:20:36
check grommet_squeeze_plate nonempty:11:22
check cable_vs_grommet empty
check grommet_vs_board_grip empty
check grip_slack empty
check plug_vs_hood_blank empty
check plug_vs_hood_blank empty -D fit=0.2
check plug_gap nonempty:1:60
check sma_seal empty
check logo_inlay_vs_hood under:0.01
check logo_filled under:0.01
check logo_opaque nonempty:1:20
check logo_min_width under:0.05
check logo_leaf_clearance empty
check logo_led_clearance empty
# extreme cables: long grip + thick cable, thin cable
for X in "-D plug_len=40 -D cable_d=5" "-D cable_d=3" "-D plug_len=24" "-D fit=0.15" "-D fit=0.6"; do
  for c in board_vs_plate plug_vs_plate hood_vs_plate hood_vs_board plug_vs_hood sma_vs_plate_board \
           coil_vs_plate_board coil_vs_hood screw_path cable_vs_grommet grommet_vs_board_grip grip_slack \
           nut_in_pocket board_shifted_vs_plate board_insert_path plug_vs_hood_blank; do
      # fit 0.15 leaves exactly the 0.15 mm/side that the oversize-board check adds
      [ "$X" = "-D fit=0.15" ] && [ $c = board_shifted_vs_plate ] && continue
      check $c empty $X  # word-split on purpose
  done
  check grommet_squeeze_hood nonempty:14:46 $X
  check grommet_squeeze_plate nonempty:8:28 $X
done

# ---- part meshes ----
OUT="$TMP"; [ $QUICK = 0 ] && { OUT=stl; mkdir -p stl; }
PARTS=${PARTS:-plate hood hood_logo grommet blank_plug}
for p in $PARTS; do part_stl "$p" "$OUT"; done 2>/dev/null

# ---- previews (full build only) ----
if [ $QUICK = 0 ]; then
  mkdir -p img
  render() {  # render <part> <file> <camera rot x,y,z>
    N=$((N+1))
    if scad -o "img/$2" -D "part=\"$1\"" --render --imgsize=1200,900 --colorscheme=Tomorrow \
         --autocenter --viewall --camera=0,0,0,$3,0 enclosure.scad >"$TMP/img.log" 2>&1; then
      echo "PASS img/$2"
    else echo "FAIL img/$2: $(grep -m1 ERROR "$TMP/img.log")"; FAIL=$((FAIL+1)); fi
  }
  render assembly assembly.png 60,0,30
  render exploded exploded.png 60,0,40
  render hood_multicolor hood_multicolor.png 75,0,20
  for p in plate hood grommet blank_plug; do render "$p" "$p.png" 55,0,25; done
fi

echo "---- $((N-FAIL))/$N passed"
[ $FAIL = 0 ]
