"""Reads a Look Lab recording: prints every look with its pose at the tap."""
import re, sys
P = ['stand', 'desk', 'walk', 'lean', 'TYPE', 'WALK-']
def read(path):
    d = {}
    for l in open(path):
        m = re.search(r'> D (\d+) (.*)', l)
        if m:
            for k, q in enumerate(m[2].split()):
                v = q.split(',')
                if len(v) == 4: d[int(m[1]) + k] = tuple(map(int, v))
    n = max(d) + 1; miss = [i for i in range(n) if i not in d]
    s = [d.get(i) or d[max(j for j in d if j < i)] for i in range(n)]
    return [dict(x=a, y=b, z=c, pose=(m & 63) // 8, st=m & 7, vib=bool(m & 64), tap=bool(m & 128)) for a, b, c, m in s], miss
def looks(s):
    out = []; i = 0
    while i < len(s):
        if s[i]['st'] == 2:
            j = i
            while j < len(s) and s[j]['st'] == 2: j += 1
            out.append((i, next((k for k in range(i, j) if s[k]['tap']), None), j)); i = j
        else: i += 1
    return out
if __name__ == '__main__':
    s, miss = read(sys.argv[1]); print(len(s), 'samples,', len(miss), 'missing')
    for a, t, b in looks(s):
        q = t if t is not None else b - 5
        mean = lambda r: tuple(round(sum(e[k] for e in r) / len(r)) for k in 'xyz')
        print('%-6s start %5d tap %s  rest %-20s at tap %-20s  path z %s' % (P[s[a]['pose']], a, '%4.1fs' % ((t - a) / 10) if t else 'none', mean(s[max(0, a - 10):a]), mean(s[max(a, q - 5):q]), ' '.join(str(e['z']) for e in s[a:q + 1][::2])))
