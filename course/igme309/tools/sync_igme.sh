#!/usr/bin/env bash
# Copy every igme/*.h into every example's src/ (each project compiles only its own src/).
cd "$(dirname "$0")/.." || exit 1
for d in */src; do cp igme/*.h "$d/"; done
echo "igme headers synced into $(ls -d */src | wc -l) projects"
