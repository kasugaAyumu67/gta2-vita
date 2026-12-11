#!/bin/bash
# Runs inside vitasdk/vitasdk. Lifts the game and links the VPK.
# /game  = the user's GTA 2 folder (read-only mount)
# /src   = the repo (writable)
# Output: /src/build_out/gta2_vita.vpk. Game-derived intermediate files are deleted at the end.
set -euo pipefail
W=/src
export DEBIAN_FRONTEND=noninteractive

if ! python3 -c "import capstone, pefile" 2>/dev/null; then
  apt-get update -qq >/dev/null
  apt-get install -y -qq python3 python3-capstone python3-pefile >/dev/null
fi

rm -rf "$W/port/extract" "$W/port/work" "$W/build" "$W/build_out"
mkdir -p "$W/port/work/extract_tmp" "$W/port/work/lift" "$W/build_out"

echo "== extract"
python3 "$W/port/tools/setup_build.py" extract --folder /game \
  --work "$W/port/work/extract_tmp" --game "$W/port/extract/game" > "$W/port/work/extract.log" 2>&1 \
  || { echo "extract failed, see port/work/extract.log (counts only here)"; tail -n 5 "$W/port/work/extract.log"; exit 1; }

echo "== lift gta2.exe and binkw32.dll"
python3 "$W/port/tools/setup_build.py" lift \
  --game "$W/port/extract/game" --toolkit "$W/winrecomp" --config "$W/port/config" \
  --work "$W/port/work/lift" > "$W/port/work/lift.log" 2>&1 \
  || { echo "lift failed"; tail -n 5 "$W/port/work/lift.log"; exit 1; }
gen_gta=$(ls "$W/port/work/lift/gen/gta2/src"/*.c 2>/dev/null | wc -l)
gen_bink=$(ls "$W/port/work/lift/gen/bink/src"/*.c 2>/dev/null | wc -l)
echo "generated: gta2 $gen_gta files, bink $gen_bink files"
test "$gen_gta" -gt 0 && test "$gen_bink" -gt 0 || { echo "lift produced no code"; exit 1; }

echo "== build VPK"
cmake -S "$W/vita" -B "$W/build" \
  -DGTA2_GEN_DIR="$W/port/work/lift/gen/gta2/src" \
  -DGTA2_BINK_GEN_DIR="$W/port/work/lift/gen/bink/src" \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" > "$W/port/work/configure.log" 2>&1 \
  || { echo "cmake configure failed"; tail -n 5 "$W/port/work/configure.log"; exit 1; }
cmake --build "$W/build" -j"$(nproc)" > "$W/port/work/build.log" 2>&1 \
  || { echo "build failed"; grep -m5 -i "error" "$W/port/work/build.log" | cut -c1-200; exit 1; }

cp "$W/build/gta2_vita.vpk" "$W/build_out/gta2_vita.vpk"
echo "== cleanup game-derived files"
rm -rf "$W/port/extract" "$W/port/work" "$W/build"
echo "done: build_out/gta2_vita.vpk"
