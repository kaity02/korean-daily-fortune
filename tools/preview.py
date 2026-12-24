"""Draws every screen on the computer: preview/screens.png and preview/scenes.png.
Usage: python3 tools/preview.py [YEAR MONTH DAY]    (after: pio run -e sim)"""
import os, subprocess, sys
from PIL import Image
day = sys.argv[1:4] if len(sys.argv) > 3 else ['2026', '5', '5']
os.makedirs('preview', exist_ok=True)
def sim(*a):
    r = subprocess.run(['.pio/build/sim/program', 'preview', *a], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stdout + r.stderr)
    return r.stdout
def sheet(shots, name):
    out = Image.new('RGB', (len(shots) // 2 * 325 + 10, 490), 'white')
    for i, im in enumerate(shots): out.paste(im, (5 + i % (len(shots) // 2) * 325, 3 + i // (len(shots) // 2) * 245))
    out.save(f'preview/{name}.png')
print(sim(*day), end='')
sheet([Image.open(f'preview/{i}.ppm').copy() for i in range(1, 9)], 'screens')
scenes = []
for d, hour in (('2026 12 5', 2), ('2026 1 15', 7.3), ('2026 9 27', 12), ('2026 4 12', 18.6), ('2026 7 14', 21.5), ('2026 10 20', 16.8)):
    sim(*d.split(), 'scene', str(hour)); scenes.append(Image.open('preview/scene.ppm').copy())
sheet(scenes, 'scenes')
