#!/usr/bin/env bash
# Hope engine regression harness.
#
#   ./docs/run_tests.sh            pixel baselines + JS language checks
#   ./docs/run_tests.sh --rebase   refresh the pixel baselines from current output
#
# Exit code 0 = everything matches.
#
# This script lives in docs/ but operates on the project root (one level up), so
# every path it touches (build/, examples/) is resolved relative to that root.
set -u

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT" || exit 1

BIN="build/bin/hope.exe"
BASE="build/baseline"
OUT="build/reg"
REBASE=0
[ "${1:-}" = "--rebase" ] && REBASE=1

if [ ! -x "$BIN" ]; then
  echo "hope: $BIN not built yet (cmake --build build)" >&2
  exit 1
fi
mkdir -p "$OUT" "$BASE"
[ "$REBASE" = 1 ] && echo "== refreshing baselines =="

fail=0

# ---------------- 1. pixel baselines ----------------
# `--dump` is headless and chrome-less, so identical geometry gives identical bytes.
# A non-zero exit is a hard failure: the engine must tear down cleanly even on
# pages that register timers (a bad free() there once corrupted the heap at exit).
for f in boxes css css-cascade css-props dom-api dom-mutation event flex globals hello hover html-parse image inline-fx cursor js-arrow js-features js js-builtins grid layout scroll svg-shapes svg-text svg-fx stack table timers bfc js-gc vertical emoji anim form css-vars sel-api details-dialog canvas canvas2 css-effects scroll-nav dom-traversal observer-fullscreen pointer-events ime-drag js-runtime sticky gradients fireworks picture-srcset image-map media shadow-dom custom-elements contenteditable font-face form-api pseudo-text border-image smooth-scroll form-bubble; do
  html="examples/$f.html"
  [ -f "$html" ] || continue
  bmp="$OUT/$f.bmp"
  "$BIN" "$html" --width 400 --height 600 --dump "$bmp" >/dev/null 2>&1
  rc=$?
  if [ "$rc" != 0 ]; then
    printf '  %-12s CRASH (exit %s)\n' "$f" "$rc"
    fail=1
    continue
  fi
  if [ "$REBASE" = 1 ]; then
    cp "$bmp" "$BASE/$f.bmp"
    printf '  %-12s rebased\n' "$f"
    continue
  fi
  if [ ! -f "$BASE/$f.bmp" ]; then
    printf '  %-12s SKIP (no baseline)\n' "$f"
    continue
  fi
  if cmp -s "$bmp" "$BASE/$f.bmp"; then
    printf '  %-12s OK\n' "$f"
  else
    printf '  %-12s DIFF\n' "$f"
    fail=1
  fi
done

# ---------------- 2. JS language checks ----------------
# Each assertion page runs its own checks and writes a "PASS n/n" summary into
# #out; HOPE_TEST_TEXT dumps that element's text so we can assert on it.
# js-modern  : syntax + language semantics
# js-builtins: standard built-in library (Date/Map/Set/Array/String/Number/Math/Object)
# dom-api    : DOM query/traversal/geometry/events/dispatchEvent
# dom-mutation: DOM mutation APIs + MutationObserver (needs live JS, so it is a script check)
# globals    : performance/history/localStorage/sessionStorage/console extensions
# html-parse : parser fault-tolerance (auto-closing, table/select/template)
# css-layout-matrix: layout property matrix (box model / flow / flex / grid / table)
# eventloop  : task/microtask order + 4 ms nesting clamp (needs wall time: page:wait)
# js-gc      : conservative GC (__gc/__gcStats, garbage cycles, survivors, gen/promise)
for spec in js-modern js-builtins dom-api dom-mutation globals html-parse css-layout-matrix eventloop:1.2 js-gc:0.5 js-runtime sticky gradients; do
  f="${spec%%:*}"
  wait_s=""
  [ "$f" != "$spec" ] && wait_s="${spec#*:}"
  html="examples/$f.html"
  [ -f "$html" ] || continue
  if [ -n "$wait_s" ]; then
    out="$(HOPE_TEST_TEXT=out HOPE_TEST_WAIT="$wait_s" "$BIN" "$html" \
            --width 400 --height 600 --dump "$OUT/$f.bmp" 2>&1)"
  else
    out="$(HOPE_TEST_TEXT=out "$BIN" "$html" \
            --width 400 --height 600 --dump "$OUT/$f.bmp" 2>&1)"
  fi
  rc=$?
  if [ "$rc" != 0 ]; then
    printf '  %-12s CRASH (exit %s)\n' "$f" "$rc"
    fail=1
    continue
  fi
  title="$(printf '%s\n' "$out" | grep -o 'PASS [0-9]*/[0-9]*\|FAIL [0-9]*/[0-9]*' | head -1)"
  if [ -z "$title" ]; then
    printf '  %-12s NO RESULT (script did not run)\n' "$f"
    fail=1
  elif [ "${title#PASS}" = "$title" ]; then
    printf '  %-12s %s\n' "$f" "$title"
    printf '%s\n' "$out" | grep -o 'FAIL [^|]*' | head -20
    fail=1
  else
    printf '  %-12s %s\n' "$f" "$title"
  fi
done

# ---------------- 3. ES modules (headless) ----------------
# Covers the §7.9 surface: default/named imports, `import * as ns`, renamed
# imports, `export * from`, renamed re-exports, nested relative resolution and
# `import.meta.url` for both an imported module and the entry module.
mkdir -p "$OUT/mod/sub"
cat > "$OUT/mod/util.js" <<'EOF'
export const PI2 = Math.PI * 2;
export function area(r) { return PI2 * r * r / 2; }
export default function greet(n) { return "hi " + n; }
export const NAME = "util";
export const META = import.meta.url;
EOF
cat > "$OUT/mod/barrel.js" <<'EOF'
export * from "./util.js";
export { area as circleArea } from "./util.js";
EOF
cat > "$OUT/mod/sub/deep.js" <<'EOF'
export const DEEP = "deep";
EOF
cat > "$OUT/mod/main.js" <<'EOF'
import greet, { PI2, area } from "./util.js";
import * as util from "./util.js";
import { area as al } from "./util.js";
import * as barrel from "./barrel.js";
import { DEEP } from "./sub/deep.js";
console.log(greet("hope"), PI2.toFixed(2), area(1).toFixed(2));
console.log("ns", util.NAME, util.area(2).toFixed(4));
console.log("renamed", al(1).toFixed(2));
console.log("star", barrel.NAME, barrel.area(1).toFixed(2));
console.log("reexport-renamed", barrel.circleArea(1).toFixed(2));
console.log("nested", DEEP);
console.log("meta", util.META.indexOf("util.js") >= 0);
console.log("entry-meta", import.meta.url.indexOf("main.js") >= 0);
import("./sub/deep.js").then(function (ns) { console.log("dyn", ns.DEEP); });
import("./missing.js").then(function () { console.log("dyn-bad", "resolved"); },
                            function (e) { console.log("dyn-bad", "rejected"); });
import(42).then(function () { console.log("dyn-num", "resolved"); },
                function (e) { console.log("dyn-num", "rejected"); });
EOF
modout="$("$BIN" --module "$OUT/mod/main.js" 2>&1 | tr -d '\r')"
modwant='hi hope 6.28 3.14
ns util 12.5664
renamed 3.14
star util 3.14
reexport-renamed 3.14
nested deep
meta true
entry-meta true
dyn deep
dyn-bad rejected
dyn-num rejected'
if [ "$modout" = "$modwant" ]; then
  echo "  es-modules   OK"
else
  echo "  es-modules   FAIL"
  printf '%s\n' "$modout"
  fail=1
fi

# ---------------- 3a2. form controls (v0.23) ----------------
# Click hooks toggle controls / radio groups / select / label / submit / reset;
# the page records states from listeners and prints assertions after the wait.
formout="$(HOPE_TEST_CLICK="cb1;r2;sel;lbl2;subm;rset" HOPE_TEST_WAIT=0.4 \
            HOPE_TEST_TEXT=out "$BIN" examples/form.html --width 500 --height 700 \
            --dump "$OUT/form.bmp" 2>&1)"
if printf '%s\n' "$formout" | grep -q 'PASS 24/24'; then
  echo "  form         PASS 24/24"
else
  echo "  form         FAIL"
  printf '%s\n' "$formout" | grep 'FAIL' | head -5
  fail=1
fi
# keyboard editing: type two code points into the text input
formout2="$(HOPE_TEST_FORM_TYPE="t1:XY" HOPE_TEST_FORM_SNAP=t1 \
              "$BIN" examples/form.html --width 500 --height 700 \
              --dump "$OUT/form.bmp" 2>&1)"
if printf '%s\n' "$formout2" | grep -q 'FORM-SNAP t1 value=程序化XY'; then
  echo "  form键入      OK"
else
  echo "  form键入      FAIL"
  fail=1
fi

# ---------------- 3a3. CSS custom properties / var() (v0.24) ----------------
varout="$(HOPE_TEST_TEXT=out "$BIN" examples/css-vars.html --width 500 --height 500 \
          --dump "$OUT/css-vars.bmp" 2>&1)"
if printf '%s\n' "$varout" | grep -q 'PASS 11/11'; then
  echo "  css-vars     PASS 11/11"
else
  echo "  css-vars     FAIL"
  printf '%s\n' "$varout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a4. Selection / Range API (v0.25) ----------------
selapiout="$(HOPE_TEST_TEXT=out "$BIN" examples/sel-api.html --width 500 --height 500 \
             --dump "$OUT/sel-api.bmp" 2>&1)"
if printf '%s\n' "$selapiout" | grep -q 'PASS 23/23'; then
  echo "  sel-api      PASS 23/23"
else
  echo "  sel-api      FAIL"
  printf '%s\n' "$selapiout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a5. details / dialog (v0.26) ----------------
ddout="$(HOPE_TEST_CLICK="sum1;sum2" HOPE_TEST_WAIT=0.4 HOPE_TEST_TEXT=out \
         "$BIN" examples/details-dialog.html --width 500 --height 500 \
         --dump "$OUT/details-dialog.bmp" 2>&1)"
if printf '%s\n' "$ddout" | grep -q 'PASS 18/18'; then
  echo "  details-dlg  PASS 18/18"
else
  echo "  details-dlg  FAIL"
  printf '%s\n' "$ddout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6. canvas 2D (v0.27) ----------------
canvout="$(HOPE_TEST_TEXT=out "$BIN" examples/canvas.html --width 500 --height 500 \
           --dump "$OUT/canvas.bmp" 2>&1)"
if printf '%s\n' "$canvout" | grep -q 'PASS 16/16'; then
  echo "  canvas       PASS 16/16"
else
  echo "  canvas       FAIL"
  printf '%s\n' "$canvout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6c. CSS effects v0.35 ----------------
fxout="$(HOPE_TEST_TEXT=out "$BIN" examples/css-effects.html --width 500 --height 500 \
         --dump "$OUT/css-effects.bmp" 2>&1)"
if printf '%s\n' "$fxout" | grep -q 'PASS 10/10'; then
  echo "  css-effects PASS 10/10"
else
  echo "  css-effects FAIL"
  fail=1
fi

# ---------------- 3a6a. canvas 2D extensions (v0.34) ----------------
# Paths (rect/curves/ellipse/arcTo/transform), fill rules, line cap/join/dash,
# linear/radial/conic gradients, patterns, text, drawImage and toDataURL.
c2out="$(HOPE_TEST_TEXT=out "$BIN" examples/canvas2.html --width 500 --height 500 \
         --dump "$OUT/canvas2.bmp" 2>&1)"
if printf '%s\n' "$c2out" | grep -q 'PASS 57/57'; then
  echo "  canvas2      PASS 57/57"
else
  echo "  canvas2      FAIL"
  printf '%s\n' "$c2out" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6d. picture / srcset candidate selection (v0.35) ----------------
picout="$(HOPE_TEST_TEXT=out "$BIN" examples/picture-srcset.html --width 400 --height 600 \
         --dump "$OUT/picture-srcset.bmp" 2>&1)"
if printf '%s\n' "$picout" | grep -q 'PASS 8/8'; then
  echo "  picture      PASS 8/8"
else
  echo "  picture      FAIL"
  printf '%s\n' "$picout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6e. client-side image map (v0.35) ----------------
imapout="$(HOPE_TEST_TEXT=out HOPE_TEST_CLICK_AT='10,10;36,36;26,28;5,40;56,40;10,60' \
           "$BIN" examples/image-map.html --width 400 --height 600 \
           --dump "$OUT/image-map.bmp" 2>&1)"
if printf '%s\n' "$imapout" | grep -q 'PASS 6/6'; then
  echo "  image-map    PASS 6/6"
else
  echo "  image-map    FAIL"
  printf '%s\n' "$imapout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6f. audio / video placeholder controls (v0.35) ----------------
mdout="$(HOPE_TEST_TEXT=out HOPE_TEST_CLICK_AT='8,10' HOPE_TEST_TICKS=1 \
         HOPE_TEST_ANIM_STEP=0.25 HOPE_TEST_WAIT=0.1 \
         "$BIN" examples/media.html --width 400 --height 600 \
         --dump "$OUT/media.bmp" 2>&1)"
if printf '%s\n' "$mdout" | grep -q 'PASS 10/10'; then
  echo "  media        PASS 10/10"
else
  echo "  media        FAIL"
  printf '%s\n' "$mdout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6b. canvas fireworks (v0.33) ----------------
# Particle-system demo on the 2D context (trail fade via translucent fillRect,
# per-particle globalAlpha + save/restore, arc/fill discs, and a
# rocket -> burst -> fade lifecycle). Doubles as a `var` shadowing regression
# guard: an inner `var i` used to hijack an outer same-named counter and turn
# the simulation loop into an endless loop.
fwout="$(HOPE_TEST_TEXT=out "$BIN" examples/fireworks.html --width 400 --height 600 \
          --dump "$OUT/fireworks.bmp" 2>&1)"
if printf '%s\n' "$fwout" | grep -q 'PASS 26/26'; then
  echo "  fireworks    PASS 26/26"
else
  echo "  fireworks    FAIL"
  printf '%s\n' "$fwout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a6c. picture / image-map / media (v0.35) ----------------
for spec in "picture-srcset:8:8" "image-map:6:6" "media:10:10"; do
  name="${spec%%:*}"; rest="${spec#*:}"; want="${rest#*:}"
  extra=""
  case "$name" in
    image-map) extra="HOPE_TEST_CLICK_AT=10,10;36,36;26,28;5,40;56,40;10,60" ;;
    media) extra="HOPE_TEST_CLICK_AT=8,10 HOPE_TEST_TICKS=1 HOPE_TEST_ANIM_STEP=0.25" ;;
  esac
  pout="$(env $extra HOPE_TEST_TEXT=out "$BIN" "examples/$name.html" --width 400 --height 600 \
          --dump "$OUT/$name.bmp" 2>&1)"
  if printf '%s\n' "$pout" | grep -q "PASS $want/$want"; then
    printf '  %-12s PASS %s/%s\n' "$name" "$want" "$want"
  else
    echo "  $name       FAIL"
    printf '%s\n' "$pout" | grep 'FAIL' | head -5
    fail=1
  fi
done

# ---------------- 3a6d. Shadow DOM / custom elements / contenteditable (v0.35) ----------------
for spec in "shadow-dom:7:7" "custom-elements:7:7" "contenteditable:4:4"; do
  name="${spec%%:*}"; rest="${spec#*:}"; want="${rest#*:}"
  extra=""
  [ "$name" = contenteditable ] && extra='HOPE_TEST_EDIT=e:XY\bZ HOPE_TEST_WAIT=0.1'
  eout="$(env $extra HOPE_TEST_TEXT=out "$BIN" "examples/$name.html" --width 400 --height 600 \
          --dump "$OUT/$name.bmp" 2>&1)"
  if printf '%s\n' "$eout" | grep -q "PASS $want/$want"; then
    printf '  %-14s PASS %s/%s\n' "$name" "$want" "$want"
  else
    echo "  $name       FAIL"
    printf '%s\n' "$eout" | grep 'FAIL' | head -5
    fail=1
  fi
done

# ---------------- 3a6e. @font-face + form API (v0.36) ----------------
ffout="$(HOPE_TEST_TEXT=out "$BIN" examples/font-face.html --width 400 --height 600 \
        --dump "$OUT/font-face.bmp" 2>&1)"
if printf '%s\n' "$ffout" | grep -q 'PASS 6/6'; then
  echo "  font-face      PASS 6/6"
else
  echo "  font-face      FAIL"; fail=1
fi
faout="$(HOPE_TEST_TEXT=out "$BIN" examples/form-api.html --width 500 --height 600 \
        --dump "$OUT/form-api.bmp" 2>&1)"
if printf '%s\n' "$faout" | grep -q 'PASS 13/13'; then
  echo "  form-api       PASS 13/13"
else
  echo "  form-api       FAIL"; fail=1
fi

# ---------------- 3a6f. ::first-line / ::first-letter / ::selection (批次 H) ----------------
ptout="$(HOPE_TEST_TEXT=out "$BIN" examples/pseudo-text.html --width 400 --height 600 \
        --dump "$OUT/pseudo-text.bmp" 2>&1)"
if printf '%s\n' "$ptout" | grep -q 'PASS 4/4'; then
  echo "  pseudo-text    PASS 4/4"
else
  echo "  pseudo-text    FAIL"; fail=1
fi
selout="$(HOPE_TEST_SEL_DRAG='10,565;230,565' "$BIN" examples/pseudo-text.html \
        --width 400 --height 600 --dump "$OUT/pseudo-text-sel.bmp" 2>&1)"
selcnt="$(python3 - "$OUT/pseudo-text-sel.bmp" <<'PYEOF'
import struct, sys
d = open(sys.argv[1], "rb").read()
off = struct.unpack("<I", d[10:14])[0]
w = struct.unpack("<i", d[18:22])[0]
h = struct.unpack("<i", d[22:26])[0]
ny = nb = 0
for yy in range(h):
    row = off + (h - 1 - yy) * w * 4
    for x in range(0, w, 2):
        o = row + x * 4
        b, g, r, a = d[o:o+4]
        if abs(r-255) <= 20 and abs(g-204) <= 20 and abs(b) <= 25: ny += 1
        if r <= 20 and g <= 20 and abs(b-255) <= 20: nb += 1
print(ny, nb)
PYEOF
)"
if [ "$(printf '%s\n' "$selcnt" | awk '$1>200 && $2>50 {print "ok"}')" = "ok" ]; then
  echo "  pseudo-sel     ::selection palette OK ($selcnt)"
else
  echo "  pseudo-sel     FAIL ($selcnt)"; fail=1
fi

# ---------------- 3a6g. border-image repeat/outset (批次 H) ----------------
biout="$(HOPE_TEST_TEXT=rects "$BIN" examples/border-image.html --width 400 --height 600 \
        --dump "$OUT/border-image.bmp" 2>&1)"
birect="$(printf '%s\n' "$biout" | grep -o 'b1:[0-9]*,[0-9]*' | head -1)"
if [ -n "$birect" ]; then
  bicnt="$(python3 - "$OUT/border-image.bmp" <<'PYEOF'
import struct, sys
d = open(sys.argv[1], "rb").read()
off = struct.unpack("<I", d[10:14])[0]
w = struct.unpack("<i", d[18:22])[0]
h = struct.unpack("<i", d[22:26])[0]
nr = ng = 0
for yy in range(h):
    row = off + (h - 1 - yy) * w * 4
    for x in range(w):
        o = row + x * 4
        b, g, r, a = d[o:o+4]
        if r >= 248 and g <= 10 and b <= 10: nr += 1
        if g >= 248 and r <= 10 and b <= 10: ng += 1
print(nr, ng)
PYEOF
)"
  echo "  border-image   corners ($bicnt, want >200 each)"
  case "$bicnt" in *" "*) [ "$(echo "$bicnt" | awk '$1>200 && $2>200 {print "ok"}')" = "ok" ] || fail=1 ;; *) fail=1 ;; esac
else
  echo "  border-image   FAIL (no rects)"; fail=1
fi

# ---------------- 3a6h. scroll-behavior: smooth (批次 H) ----------------
# Both scrolls on the page start animated; ANIM_STEP/TICKS advance the clock
# deterministically: 3 ticks land mid-flight (~298 of a 400px target, the exact
# ease-in-out value), 10 ticks land on the exact target.
sscheck() {  # $1 = ticks ; echoes "<scroll> <redtop> <passcount>"
  HOPE_TEST_ANIM_STEP=0.1 HOPE_TEST_TICKS="$1" HOPE_TEST_TEXT=out "$BIN" \
    examples/smooth-scroll.html --width 400 --height 600 \
    --dump "$OUT/smooth-scroll.bmp" 2>&1 \
  | { ssout="$(cat)"
      ssval="$(printf '%s\n' "$ssout" | grep -o 'scroll [0-9]*' | head -1 | cut -d' ' -f2)"
      ssred="$(python3 - "$OUT/smooth-scroll.bmp" <<'PYEOF'
import struct, sys
d = open(sys.argv[1], "rb").read()
off = struct.unpack("<I", d[10:14])[0]
w = struct.unpack("<i", d[18:22])[0]
h = struct.unpack("<i", d[22:26])[0]
for yy in range(h):
    row = off + (h - 1 - yy) * w * 4
    for x in range(0, w, 2):
        o = row + x * 4
        b, g, r, a = d[o:o+4]
        if abs(r - 192) <= 25 and g <= 40 and b <= 40:
            print(yy); raise SystemExit
print(-1)
PYEOF
)"
      sspass="$(printf '%s\n' "$ssout" | grep -c 'PASS 1/1')"
      echo "$ssval $ssred $sspass"
    }
}
ss3="$(sscheck 3)"; ss10="$(sscheck 10)"
ss3red="$(printf '%s\n' "$ss3" | awk '{print $2}')"
if [ "$(printf '%s\n' "$ss3" | awk '$1>=290 && $1<=305 && $2>0 && $3==1 {print "ok"}')" = "ok" ] \
   && [ "$(printf '%s\n' "$ss10" | awk -v lim="$ss3red" '$1>=399 && $2>0 && $2<lim && $3==1 {print "ok"}')" = "ok" ]; then
  echo "  smooth-scroll  page+element anim OK ($(printf '%s' "$ss3" | tr '\n' ' ') -> $(printf '%s' "$ss10" | tr '\n' ' '))"
else
  echo "  smooth-scroll  FAIL"; fail=1
fi

# ---------------- 3a6i. reportValidity() validation bubble (批次 H) ----------------
# Count the bubble's #9a9a9a border below the input; the card border is #ccc and
# therefore does not collide with this scan.  The same page is dumped visible,
# after expiry, and after a dismissing page press.
bubble_count() {
  python3 - "$1" <<'PYEOF'
import struct, sys
d = open(sys.argv[1], "rb").read()
off = struct.unpack("<I", d[10:14])[0]
w = struct.unpack("<i", d[18:22])[0]
h = struct.unpack("<i", d[22:26])[0]
n = 0
for yy in range(115, 190):
    row = off + (h - 1 - yy) * w * 4
    for x in range(80, 261):
        o = row + x * 4
        b, g, r, a = d[o:o+4]
        if abs(r - 154) <= 3 and abs(g - 154) <= 3 and abs(b - 154) <= 3:
            n += 1
print(n)
PYEOF
}
bvout="$(HOPE_TEST_TEXT=out HOPE_TEST_ANIM_STEP=0.1 HOPE_TEST_TICKS=1 "$BIN" \
        examples/form-bubble.html --width 400 --height 600 \
        --dump "$OUT/form-bubble-visible.bmp" 2>&1)"
bvcount="$(bubble_count "$OUT/form-bubble-visible.bmp")"
bxout="$(HOPE_TEST_TEXT=out HOPE_TEST_ANIM_STEP=0.1 HOPE_TEST_TICKS=60 "$BIN" \
        examples/form-bubble.html --width 400 --height 600 \
        --dump "$OUT/form-bubble-expired.bmp" 2>&1)"
bxcount="$(bubble_count "$OUT/form-bubble-expired.bmp")"
bcout="$(HOPE_TEST_TEXT=out HOPE_TEST_CLICK_AT=200,550 "$BIN" \
        examples/form-bubble.html --width 400 --height 600 \
        --dump "$OUT/form-bubble-clicked.bmp" 2>&1)"
bccount="$(bubble_count "$OUT/form-bubble-clicked.bmp")"
if printf '%s\n' "$bvout" | grep -q 'PASS 2/2' \
   && printf '%s\n' "$bvout" | grep -q 'bubble Please fill out this field.' \
   && [ "$bvcount" -gt 200 ] \
   && ! printf '%s\n' "$bxout" | grep -q 'bubble Please fill out this field.' \
   && [ "$bxcount" -lt 100 ] \
   && ! printf '%s\n' "$bcout" | grep -q 'bubble Please fill out this field.' \
   && [ "$bccount" -lt 100 ]; then
  echo "  form-bubble    show/expire/click OK ($bvcount/$bxcount/$bccount)"
else
  echo "  form-bubble    FAIL ($bvcount/$bxcount/$bccount)"; fail=1
fi

# ---------------- 3a7. scroll API + navigation events (v0.28) ----------------
snout="$(HOPE_TEST_WAIT=0.2 HOPE_TEST_TEXT=out "$BIN" examples/scroll-nav.html \
        --width 500 --height 500 --dump "$OUT/scroll-nav.bmp" 2>&1)"
if printf '%s\n' "$snout" | grep -q 'PASS 13/13'; then
  echo "  scroll-nav   PASS 13/13"
else
  echo "  scroll-nav   FAIL"
  printf '%s\n' "$snout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a8. NodeIterator / TreeWalker + document.write (v0.28) ----------------
dtout="$(HOPE_TEST_TEXT=out "$BIN" examples/dom-traversal.html \
        --width 500 --height 900 --dump "$OUT/dom-traversal.bmp" 2>&1)"
if printf '%s\n' "$dtout" | grep -q 'PASS 35/35'; then
  echo "  dom-traversal PASS 35/35"
else
  echo "  dom-traversal FAIL"
  printf '%s\n' "$dtout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a9. Observers + Fullscreen (v0.28) ----------------
ofout="$(HOPE_TEST_WAIT=0.3 HOPE_TEST_TEXT=out "$BIN" examples/observer-fullscreen.html \
        --width 500 --height 500 --dump "$OUT/observer-fullscreen.bmp" 2>&1)"
if printf '%s\n' "$ofout" | grep -q 'PASS 20/20'; then
  echo "  observers    PASS 20/20"
else
  echo "  observers    FAIL"
  printf '%s\n' "$ofout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a10. Pointer / wheel / contextmenu (v0.29) ----------------
peout="$(HOPE_TEST_WAIT=0.2 HOPE_TEST_TEXT=out HOPE_TEST_POINTER=100,100 \
         HOPE_TEST_CONTEXTMENU=100,100,2 HOPE_TEST_WHEEL_EX=100,100,12,-96,7,1 \
         "$BIN" examples/pointer-events.html \
         --width 400 --height 600 --dump "$OUT/pointer-events.bmp" 2>&1)"
if printf '%s\n' "$peout" | grep -q 'PASS 33/33'; then
  echo "  pointer-evts PASS 33/33"
else
  echo "  pointer-evts FAIL"
  printf '%s\n' "$peout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3a11. Body IME + drag-and-drop (v0.29) ----------------
idout="$(HOPE_TEST_WAIT=0.2 HOPE_TEST_TEXT=out HOPE_TEST_BODY_IME=ni-hao \
         HOPE_TEST_DRAG=100,70,100,130 HOPE_TEST_DROP_FILES=100,190,C:/tmp/test.txt \
         "$BIN" examples/ime-drag.html \
         --width 400 --height 600 --dump "$OUT/ime-drag.bmp" 2>&1)"
if printf '%s\n' "$idout" | grep -q 'PASS 13/13'; then
  echo "  ime-drag     PASS 13/13"
else
  echo "  ime-drag     FAIL"
  printf '%s\n' "$idout" | grep 'FAIL' | head -5
  fail=1
fi

# ---------------- 3b. page text selection (drag + copy) ----------------
# A synthetic drag over hello.html's h1 must copy exactly "pe — 希"; the
# sentinel seed keeps a stale system clipboard from faking a pass.
selout="$(HOPE_TEST_CLIPBOARD="@@SENTINEL@@" HOPE_TEST_SEL_DRAG="40,100;200,100" \
          HOPE_TEST_SEL=COPY "$BIN" examples/hello.html \
          --width 500 --height 400 --dump "$OUT/sel.bmp" 2>&1)"
if [ $? = 0 ] && printf '%s' "$selout" | grep -q 'SEL-COPY: pe — 希'; then
  echo "  sel-drag     OK"
else
  echo "  sel-drag     FAIL"
  printf '%s\n' "$selout" | grep -E 'SEL-COPY|not consumed' | head -5
  fail=1
fi

# ---------------- 3c. browser tabs (new / switch / close) ----------------
# Ctrl+T opens a blank second tab; switch:0 must return to the document tab and
# show its path in the address bar again (proves per-tab identity).
tabout="$(HOPE_TEST_TAB="CTRL_T;switch:0" "$BIN" examples/hello.html \
          --width 760 --height 500 --chrome --dump "$OUT/tabs.bmp" 2>&1)"
tabline="$(printf '%s\n' "$tabout" | grep '^tabs ' | head -1)"
if [ $? = 0 ] && printf '%s' "$tabline" | grep -q 'count=2 active=0' \
   && printf '%s' "$tabline" | grep -q 'hello.html'; then
  echo "  tabs         OK"
else
  echo "  tabs         FAIL ($tabline)"
  fail=1
fi

# ---------------- 3d. css transitions + animation clock ----------------
# HOPE_TEST_ANIM_STEP makes every tick advance the animation clock by a fixed
# amount and HOPE_TEST_TICKS pumps exactly N ticks, so N*STEP seconds is the
# deterministic animation time that HOPE_TEST_ANIM_SNAPSHOT prints.
anim_fail=0
anim_check() {
  local step="$1" ticks="$2" ident="$3" want="$4" out
  out="$(HOPE_TEST_ANIM_STEP="$step" HOPE_TEST_TICKS="$ticks" \
          HOPE_TEST_ANIM_SNAPSHOT="$ident" "$BIN" examples/anim.html \
          --width 400 --height 300 --dump "$OUT/anim.bmp" 2>&1)"
  if [ $? = 0 ] && printf '%s' "$out" | grep -q "ANIM-SNAP $ident" \
     && printf '%s' "$out" | grep -q "$want"; then
    printf '  anim %-6s %ss x%-2s OK\n' "$ident" "$step" "$ticks"
  else
    printf '  anim %-6s %ss x%-2s FAIL (want %s)\n' "$ident" "$step" "$ticks" "$want"
    printf '%s\n' "$out" | grep 'ANIM-SNAP' | head -2
    fail=1
  fi
}
anim_check 0.05  5  kf    'opacity=0.350'   # linear keyframes 25% in
anim_check 0.1   5  tr    'width=150.00'    # inline-style transition, linear
anim_check 0.1   15 slide  'ml=75.00'        # layout-property keyframes mid-flight
anim_check 0.5   5  kf    'opacity=0.200'   # fill both after 2 alternate iterations
anim_check 0.125 5  steps 'opacity=0.500'   # steps(4, end) quantisation
anim_check 0.5   8  slide 'ml=0.00'         # fill none: back to the declared value

# ---------------- 4. C unit tests (random-value driven) ----------------
# hope_tests covers base/css/html/dom/pixmap/raster with 10-round random inputs.
TESTS_BIN="build/bin/hope_tests.exe"
if [ -x "$TESTS_BIN" ]; then
  "$TESTS_BIN" | tail -1 | grep -qE "[0-9]+/[0-9]+ cases passed, [0-9]+/[0-9]+ asserts passed" || { echo "  hope_tests   FAIL"; fail=1; }
  UNIT_SUM="$("$TESTS_BIN" 2>/dev/null | grep -o '[0-9]*/[0-9]* cases passed, [0-9]*/[0-9]* asserts passed' | tail -1)"
  case "$UNIT_SUM" in
    *"0/"*) : ;; # summary contains e.g. 88/88; verify equality explicitly below
  esac
  A="${UNIT_SUM%%/*}"; REST="${UNIT_SUM#*/}"; B="${REST%% *}"
  C="${REST#*, }"; C="${C%%/*}"
  if [ "$A" = "$B" ]; then
    printf '  %-12s %s\n' "hope_tests" "$UNIT_SUM"
  else
    echo "  hope_tests   FAIL (case mismatch)"; fail=1
  fi
  # every independent function must have a dummy test
  if python3 docs/test_coverage_audit.py >/dev/null 2>&1; then
    printf '  %-12s OK\n' "test-audit"
  else
    echo "  test-audit   FAIL"; fail=1
  fi
  # a fresh random seed must still pass every case
  if HPE_TEST_SEED=13579 "$TESTS_BIN" >/dev/null 2>&1; then
    printf '  %-12s OK   seed=13579\n' "c-unit-fuzz"
  else
    echo "  c-unit-fuzz  FAIL"; fail=1
  fi
fi

echo
if [ "$fail" = 0 ]; then
  echo "ALL TESTS PASSED"
else
  echo "SOME TESTS FAILED"
fi
exit $fail
