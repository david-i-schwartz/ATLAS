#!/usr/bin/env bash
# Compile every shader in the examples with glslangValidator, the Khronos reference compiler, with no graphics card.
# The stub writes out each source while the example starts. Install: apt install glslang-tools
# Usage: tools/check_shaders.sh [folder ...]      (no args = every example that has an ofShader)
cd "$(dirname "$0")/.." || exit 1
command -v glslangValidator > /dev/null || { echo "glslangValidator is not installed"; exit 1; }
dirs=("$@"); [ ${#dirs[@]} -eq 0 ] && dirs=($(grep -l "ofShader" */src/ofApp.h | xargs -n1 dirname | xargs -n1 dirname))
bad=0; all=0
for d in "${dirs[@]}"; do
  out=$(mktemp -d)
  g++ -std=c++17 -Itools/ofstub -I"$d/src" "$d"/src/*.cpp -o "$out/run" && IGME_SHADERS="$out" "$out/run" --frames 2 > /dev/null || { echo "FAIL (build or run) $d"; bad=$((bad+1)); continue; }
  n=0
  for v in "$out"/*.vert; do                    # sources come in pairs: 0.vert and 1.frag, 2.vert and 3.frag, ...
    i=$(basename "$v" .vert); f="$out/$((i+1)).frag"; n=$((n+1))
    glslangValidator -l "$v" "$f" > "$out/log" 2>&1 || { echo "FAIL $d, program $n"; cat "$out/log"; bad=$((bad+1)); }
  done
  echo "$d: $n programs"; all=$((all+n))
done
echo "---- $all shader programs, $bad failures"
[ $bad -eq 0 ] && [ $all -gt 0 ]
