#!/usr/bin/env bash
# Standalone Sakura compile/unit smokes (no game link required).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/../source"
OUT="${TMPDIR:-/tmp}/sakura-smokes"
mkdir -p "$OUT"
fail=0

run() {
  local name="$1"; shift
  echo "=== $name ==="
  if "$@"; then echo "OK $name"; else echo "FAIL $name"; fail=1; fi
}

run gl-desktop g++ -std=c++17 -I"$SRC" -c "$ROOT/sakura_gl_compile_smoke.cpp" -o "$OUT/gl_smoke.o"
run gl-gles    g++ -std=c++17 -DSAKURA_GLES -I"$SRC" -c "$ROOT/sakura_gl_compile_smoke.cpp" -o "$OUT/gl_smoke_gles.o"
run hitbox     bash -c "g++ -std=c++17 '$ROOT/hitbox_deque_smoke.cpp' -o '$OUT/hitbox_deque_smoke' && '$OUT/hitbox_deque_smoke'"
run usermsg    bash -c "g++ -std=c++17 '$ROOT/usermsg_chain_smoke.cpp' -o '$OUT/usermsg_chain_smoke' && '$OUT/usermsg_chain_smoke'"
run exports    bash -c "cc -c '$ROOT/sakura_exports_smoke.c' -o '$OUT/sakura_exports_smoke.o'"
run team-hitbox-weapon bash -c "g++ -std=c++17 '$ROOT/team_hitbox_weapon_smoke.cpp' -o '$OUT/team_hitbox_weapon_smoke' && '$OUT/team_hitbox_weapon_smoke'"
run sendpacket-reset bash -c "g++ -std=c++17 '$ROOT/sendpacket_reset_smoke.cpp' -o '$OUT/sendpacket_reset_smoke' && '$OUT/sendpacket_reset_smoke'"

if [[ -f /usr/include/SDL2/SDL.h ]] || [[ -f /usr/include/SDL.h ]]; then
  run menu-mouse bash -c "g++ -std=c++17 -I/usr/include/SDL2 '$ROOT/menu_mouse_smoke.cpp' -lSDL2 -o '$OUT/menu_mouse_smoke' && '$OUT/menu_mouse_smoke'"
else
  echo "SKIP menu-mouse (no SDL2 headers)"
fi

exit $fail
