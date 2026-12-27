"""Compiles tools/look.h and scores it on a recording: python3 check.py data/<recording>.txt"""
import subprocess, sys, tempfile, os
from analyse import read, looks
from detect import score, old
s, miss = read(sys.argv[1]); exe = os.path.join(tempfile.mkdtemp(), 'replay')
subprocess.run(['cc', '-Wall', '-O1', '-o', exe, 'replay.c'], check=True)
o = subprocess.run([exe], input='\n'.join('%d %d %d %d' % (e['x'], e['y'], e['z'], e['vib']) for e in s), capture_output=True, text=True).stdout
ev = [tuple(map(int, l.split())) for l in o.splitlines()]
for n, f in (('old', old(s)), ('look.h', [i for i, k in ev if k == 1])):
    h, d, fa = score(s, f); L = looks(s)
    print(n, 'found', sum(h.values()), 'of', len(L), h, '| before the tap', sum(1 for x in d if x[1] >= -2), '| mean lead %.1f s' % (sum(x[1] for x in d) / len(d) / 10), '| false', fa)
early = [(i, a, b) for i, k in ev if k == 2 for a, t, b in looks(s) if a + 5 < i < b]
print('ended during a look:', early)
