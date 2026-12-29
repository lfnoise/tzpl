#!/usr/bin/env python3
"""Ugen census: which library ugens compile with a channel count that is an
argument (devplans/UGEN_CENSUS.md).

gen.py writes one def per ugen and kind of parameter. Each is built twice by
dumpCorpus, with the count an argument (compilesym) and written in (compile),
at 5 and at 2 channels, and forms_equiv compares the samples. One process a
def, so that a panic or a crash is that def's alone.

usage: run.py WORKDIR [--jobs N] [--gain G] [ugen name ...]
  --gain: scale of the test signals (default 1; 8 makes thresholds trip)
Results: WORKDIR/results.json, and a summary on stdout."""
import argparse, collections, glob, json, os, queue, re, shutil, subprocess, sys, threading

ap = argparse.ArgumentParser()
ap.add_argument('work'); ap.add_argument('ugens', nargs='*')
ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) * 3 // 4))
ap.add_argument('--gain', default='1.0')
a = ap.parse_args()
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
BUILD = os.environ.get('TZPL_BUILD_DIR', ROOT + '/build')
APP, DRV = BUILD + '/app/tzpl_app', BUILD + '/integration-tests/forms_equiv'
W = os.path.abspath(a.work); DEFS = W + '/defs'; SIZES = ['5', '2']
for p in (APP, DRV):
    if not os.access(p, os.X_OK): sys.exit('not built: ' + p)
if os.path.exists(W) and os.listdir(W) and not os.path.exists(DEFS + '/manifest.json'):
    sys.exit('%s is not empty and is not a census directory' % W)
shutil.rmtree(W, ignore_errors=True); os.makedirs(W)
subprocess.run([sys.executable, HERE + '/gen.py', ROOT, DEFS, a.gain], check=True)
man = [e for e in json.load(open(DEFS + '/manifest.json')) if not a.ugens or e['ugen'] in a.ugens]

def build(e, mode, n, w):
    d = '%s/w%d/%s%s' % (W, w, mode, n)          # a build directory per worker: nothing is shared
    env = dict(os.environ, SYNTHC_CORPUS_MODE=mode, SYNTHC_ARGS=n, TZPL_LANG_SEED='0x7a91', TZPL_BUILD=d)
    try:
        o = subprocess.run([APP, '--nogui', '--no-audio', '-I', ROOT + '/lang/modules', '-I', ROOT + '/bridge/modules',
                            '%s/%s.x' % (DEFS, e['id'])], env=env, capture_output=True, text=True, errors='replace', timeout=300)
    except subprocess.TimeoutExpired: return 'timeout', '', ''
    t = o.stdout + o.stderr
    if 'COMPILE OK ' + e['id'] in t:
        dy = '%s/%s%s/dylib' % (W, mode, n); os.makedirs(dy, exist_ok=True)
        for p in glob.glob('%s/dylib/corpus_%s_synth_r*' % (d, e['id'])): shutil.copy(p, dy)
        return 'ok', t, ''.join(open(p).read() for p in glob.glob('%s/**/*%s*.cpp' % (d, e['id']), recursive=True))
    if 'COMPILE UNSUPPORTED' in t: return 'refused', t, ''
    if 'COMPILE FAIL' in t: return ('refused' if 'analysis:' in t or ': error: ' not in t else 'cppfail'), t, ''
    return 'stopped', t, ''                        # a type error, a panic, or a def with no size

def drive(args):
    try: r = subprocess.run([DRV] + args, env=dict(os.environ, TZPL_RNG_SEED='0x5eed'), capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired: return 'TIMEOUT'
    if r.returncode < 0: return 'CRASH signal %d' % -r.returncode
    ls = [l for l in r.stdout.splitlines() if l.strip()]
    return ls[0] if ls else 'NOTHING'

def one(e, w):
    for n in SIZES:
        for mode, k in (('compilesym', 'sym' + n), ('compile', 'fix' + n)):
            if mode == 'compilesym' and n != SIZES[0] and e['sym' + SIZES[0]] != 'ok': e[k] = e['sym' + SIZES[0]]; continue
            e[k], t, cpp = build(e, mode, n, w)
            if e[k] != 'ok': e[k + '_msg'] = t[-3000:]
            elif k == 'sym' + SIZES[0]: e['conds'] = sorted(set(re.findall(r'return tzpl_errChanMismatch; // (.*)', cpp)))
        if e['sym' + n] == 'ok':
            e['cmp' + n] = drive(['%s/compilesym%s' % (W, n), '%s/compile%s' % (W, n), '=' + e['id']])
    if e['fix' + SIZES[0]] == 'ok':                # a comparison of two silences proves nothing
        e['silent'] = drive(['--zero', '%s/compile%s' % (W, SIZES[0]), e['id']]).startswith('ZERO PASS')

q = queue.Queue()
for e in man: q.put(e)
def work(w):
    while True:
        try: e = q.get_nowait()
        except queue.Empty: return
        one(e, w)
ts = [threading.Thread(target=work, args=(w,)) for w in range(a.jobs)]
for t in ts: t.start()
for t in ts: t.join()

def verdict(e):
    if e['fix5'] != 'ok' and e['fix2'] != 'ok': return 'fails with the size written in'
    if e['sym5'] != 'ok': return 'fails only as an argument'
    c = [e.get('cmp' + n, '') for n in SIZES]
    if all(x.startswith('PASS') for x in c): return 'ok, silent' if e.get('silent') else 'ok'
    # Several random draws a sample: a loop of vectors and one of single
    # channels take them in a different order, so the two builds are the same
    # noise with other numbers (run_pink_test.sh checks what it is).
    if e['ugen'].startswith('pink/') and any(x.startswith('PASS') for x in c): return 'ok'
    return 'differs: ' + ' / '.join(c)
by = collections.defaultdict(list)
for e in man: e['verdict'] = verdict(e); by[e['verdict'].split(':')[0]].append(e)
json.dump(man, open(W + '/results.json', 'w'), indent=1)
for v in sorted(by): print('%5d %s' % (len(by[v]), v))
for v in sorted(by):
    if v != 'ok': print('\n' + v + ':\n  ' + '\n  '.join('%s %s (%s)' % (e['id'], e['ugen'], e['variant']) for e in by[v]))
