#!/usr/bin/env python3
"""Compare captured frames against committed baselines.
   python tools/compare_frames.py tests/captures tests/baseline [--accept]
   For each PNG in captures: if no baseline exists, it is copied in (first run). Otherwise the mean absolute
   pixel difference is compared with the example's tolerance from tools/manifest.txt. --accept overwrites baselines.
   Exit code = number of failures."""
import sys, os, shutil
import numpy as np
from PIL import Image

def tolerances(path):
    tol = {}
    for line in open(path):
        line = line.strip()
        if not line or line.startswith('#'): continue
        parts = [p.strip() for p in line.split('|')]
        if len(parts) >= 3: tol[parts[0]] = float(parts[2])
    return tol

def main():
    if len(sys.argv) < 3:
        print(__doc__); return 2
    cap, base = sys.argv[1], sys.argv[2]
    accept = '--accept' in sys.argv
    tol = tolerances(os.path.join(os.path.dirname(__file__), 'manifest.txt'))
    os.makedirs(base, exist_ok=True)
    fails = 0
    for name in sorted(os.listdir(cap)):
        if not name.lower().endswith('.png'): continue
        key = os.path.splitext(name)[0]
        c = os.path.join(cap, name); b = os.path.join(base, name)
        if accept or not os.path.exists(b):
            shutil.copy(c, b); print(f'NEW  {key}  (baseline written)'); continue
        a = np.asarray(Image.open(c).convert('RGB'), dtype=np.int16)
        r = np.asarray(Image.open(b).convert('RGB'), dtype=np.int16)
        if a.shape != r.shape:
            print(f'FAIL {key}  size {a.shape[:2]} vs baseline {r.shape[:2]}'); fails += 1; continue
        d = np.abs(a - r)
        mean, mx = d.mean(), d.max()
        limit = tol.get(key, 6.0)
        ok = mean <= limit
        print(f'{"ok  " if ok else "FAIL"} {key}  mean diff {mean:.2f} (limit {limit:g})  max {mx}')
        if not ok:
            fails += 1
            Image.fromarray((np.clip(d * 4, 0, 255)).astype(np.uint8)).save(os.path.join(cap, key + '_diff.png'))
    print(f'---- {fails} failures')
    return fails

if __name__ == '__main__':
    sys.exit(main())
