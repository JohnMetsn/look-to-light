"""Replays detectors over a recording: found looks, delay after the buzz and before the tap, false alarms."""
import sys
from analyse import read, looks, P
def old(s):  # One Turn a Day 1.0/1.1 trial, as Kasumi
    up = ys = 0; down = 99; armed = True; f = []
    for i, e in enumerate(s):
        if e['vib']: continue
        x, y, z = e['x'], e['y'], e['z']
        down = 0 if z > -400 else min(99, down + 1)
        if not (z < -550 and -450 < x < 450): up = 0; armed = True; continue
        if up < 3: ys = (ys if up else 0) + y
        up += 1
        if up >= 3 and armed:
            armed = False
            if down <= 20 + up and ys / 3 < 500: f.append(i)
    return f
def new(s, yin=150, xin=550, hold=2, yout=170, xout=700, still=350, back=20, rearm=3):
    # read pose: tilted to the face (y low), not hanging (x). Fires on coming from an away pose within `back`, and rather still
    f = []; run = 0; away_ago = 99; armed = False; outrun = 0; p = None
    for i, e in enumerate(s):
        if e['vib']: continue
        x, y, z = e['x'], e['y'], e['z']
        away = y > yout or abs(x) > xout
        outrun = outrun + 1 if away else 0
        if outrun >= rearm: armed = True
        away_ago = 0 if away else away_ago + 1
        g = x * x + y * y + z * z
        calm = p is not None and abs(x - p[0]) + abs(y - p[1]) + abs(z - p[2]) < still and 700 ** 2 < g < 1350 ** 2
        p = (x, y, z)
        ok = y < yin and abs(x) < xin
        run = run + 1 if ok and calm else (run if ok and run and False else 0)
        if run >= hold and armed:
            armed = False
            if away_ago <= back: f.append(i)
    return f
def score(s, f, show=False):
    hit = {}; dl = []; used = set()
    for a, t, b in looks(s):
        h = next((i for i in f if a <= i < b + 8), None)
        if h is not None: hit[P[s[a]['pose']]] = hit.get(P[s[a]['pose']], 0) + 1; dl.append((h - a, t - h)); used |= {i for i in f if a <= i < b + 12}
    fa = [(P[s[i]['pose']], s[i]['st'], i) for i in f if i not in used]
    return hit, dl, fa
if __name__ == '__main__':
    s, _ = read(sys.argv[1])
    for q in (4, 5):
        r = [e for e in s if e['pose'] == q and e['st'] == 3]
        for k in 'xyz':
            v = sorted(e[k] for e in r); print(P[q], k, [v[int(len(v) * a)] for a in (0, .05, .25, .5, .75, .95, .999)])
    for n, f in (('old', old(s)), ('new', new(s))):
        h, dl, fa = score(s, f); print(n, sum(h.values()), h, 'fire-buzz', [d[0] for d in dl], 'before tap', [d[1] for d in dl], 'FALSE', fa)
    print('grid')
    for yin in (100, 150, 200, 250):
        for hold in (1, 2, 3):
            for still in (250, 350, 500, 700):
                h, dl, fa = score(s, new(s, yin=yin, hold=hold, still=still))
                print(yin, hold, still, sum(h.values()), h, 'mean before tap %.1f' % (sum(d[1] for d in dl) / max(1, len(dl))), 'false', len(fa))
