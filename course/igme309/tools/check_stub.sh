#!/usr/bin/env bash
set -o pipefail
# Compile every example against tools/ofstub with g++ and run it headlessly for 90 frames with a key and mouse fuzz.
# Usage: tools/check_stub.sh [folder ...]      (no args = all)
cd "$(dirname "$0")/.." || exit 1
STUB=tools/ofstub
FUZZ="SPACE,0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z,A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Y,Z,+,-,=,[,],.,UP,DOWN,LEFT,RIGHT,TAB,ENTER,BACKSPACE,ESC"
dirs=("$@"); [ ${#dirs[@]} -eq 0 ] && dirs=($(ls -d */src | xargs -n1 dirname))
pass=0; fail=0
for d in "${dirs[@]}"; do
  out=/tmp/igme_$d; log=/tmp/igme_$d.log
  if g++ -std=c++17 -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wno-unused-parameter -Wno-sign-compare \
        -I"$STUB" -I"$d/src" "$d"/src/*.cpp -o "$out" > "$log" 2>&1; then
    if ASAN_OPTIONS=detect_leaks=0 IGME_MAX_FRAMES=400 "$out" --frames 200 --keys "$FUZZ" --mouse >> "$log" 2>&1; then
      echo "PASS $d"; pass=$((pass+1))
    else
      echo "FAIL (run)   $d   see $log"; fail=$((fail+1)); [ -n "$CI" ] && tail -40 "$log"
    fi
  else
    echo "FAIL (build) $d   see $log"; fail=$((fail+1)); [ -n "$CI" ] && grep -E "error|Error" "$log" | head -20
  fi
done
echo "---- $pass passed, $fail failed"
[ $fail -eq 0 ]
