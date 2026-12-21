#!/usr/bin/env python3
"""The defs of the ugen census (run.py): one .x file each, and manifest.json.

Every function of common_ugens, filters and effects that returns a signal is
wrapped from its signature; what takes a buffer, an axis or a function is
written by hand below. Up to three defs a ugen: its parameters as controls of
`chans` channels (wide), as one-channel controls (shared), and as audio
inputs of `chans` channels (audio).

usage: gen.py ROOT OUTDIR [GAIN]"""
import re, sys, json, os
ROOT, OUT = sys.argv[1], sys.argv[2]
GAIN = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
M = ROOT + '/lang/modules/'
PRE = '''import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;
import effects.*;
fn C() Dim = arg("chans", 2);
fn aud(name String) S = inlet(FLOAT32, C(), name);
fn ctl(name String, lo Float, hi Float, init Float) S = control(name, lspec(lo, hi, init), C());
fn one(name String, lo Float, hi Float, init Float) S = control(name, lspec(lo, hi, init));
fn mod(name String, lo Float, hi Float, init Float) S =
	inlet(FLOAT32, C(), name) * (0.5 * (hi - lo)) + (0.5 * (hi + lo)) |> max(lo) |> min(hi);
'''
# (lo, hi, init) of a parameter by name
SPEC = [
 (r'^(fc|freq|root|minFreq|maxFreq|fm)$', (50., 5000., 440.)), (r'^(rateHz)$', (100., 12000., 8000.)),
 (r'^(rq)$', (.1, 2., .7)), (r'^(bw)$', (.1, 4., 1.)), (r'^(threshDb|ceilDb)$', (-60., 0., -20.)),
 (r'^(db|gainDb|makeupDb|driveDb)$', (-12., 12., 6.)), (r'^(ratio)$', (1., 8., 3.)),
 (r'^(delayTime|timeL|timeR|time|times|delaySec)$', (.002, .05, .01)),
 (r'^(decayTime|ringTime|dcyTime|dcy)$', (.05, 2., .5)),
 (r'^(t|u|d|dur|atk|rel|rise|fall|riseT|fallT|atkT|atkTime|lagTime|fadeinTime|sustainTime|fadeoutTime)$', (.002, .1, .02)),
 (r'^(density|rate|grainRate|speed)$', (1., 200., 40.)),
 (r'^(pwm|pos|s|damp|m|depth|fb|g|sharpness|tone|level|diffusion|vowel)$', (.05, .95, .4)),
 (r'^(numHarmonics|length)$', (2., 8., 4.)), (r'^(bits)$', (2., 12., 8.)), (r'^(freqScale)$', (1., 8., 2.5)),
 (r'^(w)$', (.5, 2., 1.5)), (r'^(p|n|k|q)$', (.25, 4., 2.)), (r'^(typ)$', (0., 3., 1.)),
 (r'^(lo|a|c)$', (.1, .9, .3)), (r'^(hi|b)$', (1.1, 3., 1.5)), (r'^(pattern)$', (.1, 1., .5))]
T = (.002, .1, .02)
OVER = {('asr', 'a'): T, ('asr', 'r'): T, ('adsr', 'a'): T, ('adsr', 'r'): T, ('adsr', 'd'): T, ('susrel', 'r'): T,
        ('decayCoeff', 'amp'): (.001, .5, .01)}
def spec(fn, p):
    if (fn, p) in OVER: return OVER[(fn, p)]
    for r, s in SPEC:
        if re.match(r, p): return s
    return (-1., 1., .5)
LIT = {'maxDelayTime': '0.1', 'maxDelaySec': '0.1', 'maxTime': '0.1', 'maxSpread': '0.1', 'windowSec': '0.05', 'size': '1.0',
       'delaySec': '0.01', 'diffusion': '0.5', 'tableLen': '1024', 'numTables': '10', 'stages': '6', 'phase0': '0.0',
       'offset': '0', 'a': '0.05', 'delayTime': '0.02'}
FIXED = ('maxDelayTime', 'maxDelaySec', 'offset')
# parameters a ugen reads as fixed: a value per channel known when the node is made
INIT = {('combn', 'delayTime'), ('alpasn', 'delayTime'), ('delayn', 'delayTime')}
POS = set('log log2 log10 log1p sqrt acosh lgamma tgamma hznn hzoct hzcents ratiocents ratiost ratiooct ampdb hzsec sechz '
          'secnn secoct seccents bpmnn bpmoct bpmcents bpmsec secbpm exprand expuni expbi explin expexp axb warp_pow swarp_pow '
          'decayCoeff decay40dB decay60dB'.split())
INTOPS = set('~ & | ^ << >> >>> clz ctz clo cto rotr rotl // gcd lcm bitCeil bitFloor bitWidth popCount hasSingleBit'.split())
SMALL = r'^(fc|freq|fm|density|lo|dur|fadeinTime|prob|rate|n)$'   # a first parameter that is not a signal input
f = lambda x: repr(float(x))
if GAIN != 1.0: PRE = PRE.replace('= inlet(FLOAT32, C(), name);', '= inlet(FLOAT32, C(), name) * %s;' % f(GAIN))
entries = []
def add(mod, ugen, var, body): entries.append((mod, ugen, var, body))

def split_params(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([<{': d += 1
        if ch in ')]>}': d -= 1
        if ch == ',' and d == 0: out.append(cur); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur)
    return [p.strip() for p in out]
def parse(mod):
    src = re.sub(r'/\*.*?\*/', '', open(M + mod + '.x').read(), flags=re.S)
    src = re.sub(r'--[^\n]*', '', src)
    for m in re.finditer(r'^fn (\w+)\s*\(', src, re.M):
        i = m.end(); d = 1
        while d: d += {'(': 1, ')': -1}.get(src[i], 0); i += 1
        ret = re.match(r'\s*(\([^)]*\)|\[S\]|\w+)?\s*[={]', src[i:])
        ps = []
        for p in split_params(src[m.end():i-1]):
            mm = re.match(r'(\w+)\s*([^=]*?)\s*(?:=\s*(.*))?$', p, re.S)
            ps.append((mm[1], mm[2].strip(), mm[3]))
        yield m[1], ps, (ret[1] if ret else None) or ''
SKIP_FN = {'chain', 'pull', 'pause', 'chansShape', 'biquad', 'biquad2', 'osc'}
def out(call, ret):
    if ret == '[S]': return call + ' join outlet'
    if ret.startswith('('):
        n = ret.count(',') + 1
        return 'let r = %s; %s r.%d outlet("o%d")' % (call, ' '.join('r.%d outlet("o%d");' % (k, k) for k in range(n-1)), n-1, n-1)
    return call + ' |> outlet'
def auto(mod):
    for name, ps, ret in parse(mod):
        if name.startswith('_') or name in SKIP_FN or name.startswith('fx') or 'BiquadCoeffs' in ret: continue
        if any(n == 'chans' and t == 'Int' for n, t, _ in ps): continue   # the AsShape overload is the one
        if any(t.startswith('fn') for _, t, _ in ps): continue
        interps = ['none', 'linear', 'cubic', 'lagrange', 'sinc'] if any(t == 'Interpolation' for _, t, _ in ps) else [None]
        sigs = [n for n, t, d in ps if t in ('S', '', 'AsSignal') and n not in FIXED and 'Rate' not in (d or '')]
        variants = ['wide'] + (['shared', 'audio'] if len(sigs) > 1 else [])
        label = name + '/%d' % len(ps) + ('c' if any(t == 'AsConstantSignal' for _, t, _ in ps) else '')
        for ip in interps:
            for v in variants:
                args = []
                for n, t, dflt in ps:
                    if t == 'Interpolation': args.append('Interpolation.' + ip)
                    elif dflt and 'Rate' in dflt: args.append('Rate.audio')
                    elif 'AsShape' in t: args.append('C()')
                    elif n in FIXED: args.append(LIT[n])
                    elif (name, n) in INIT:
                        lo, hi, i = spec(name, n)
                        args.append('(urand(C(), Rate.init) * %s + %s)' % (f(hi - lo), f(lo)))
                    elif t == 'AsConstantSignal': args.append('0.25')
                    elif t in ('Float', 'Int'): args.append(dflt or LIT.get(n, '0.5' if t == 'Float' else '4'))
                    elif n == sigs[0] and not re.match(SMALL, n):
                        args.append('(aud("%s") abs + 1.1)' % n if name in POS else 'aud("%s")' % n)
                    else:
                        lo, hi, i = spec(name, n)
                        fun = {'wide': 'ctl', 'shared': 'one', 'audio': 'mod'}[v]
                        if v == 'shared' and n == sigs[0]: fun = 'ctl'
                        args.append('%s("%s", %s, %s, %s)' % (fun, n, f(lo), f(hi), f(i)))
                add(mod, label + (' ' + ip if ip else ''), v, out('%s(%s)' % (name, ', '.join(args)), ret))
for m in ('common_ugens', 'filters', 'effects'): auto(m)

# primitive operators
src = open(M + 'synthdef.x').read()
for m in re.finditer(r'^fn (\S+) ?\(a S\) S = UnaryOp', src, re.M):
    op = m[1]; x = 'aud("x")'
    if op in POS: x = '(aud("x") abs + 1.1)'
    if op in INTOPS: x = '(aud("x") * 1000.0 |> i32)'
    add('operators', 'unary ' + op, 'wide', ('%s(%s)' % (op, x) if op.isidentifier() else '(%s%s)' % (op, x)) + ' f32 |> outlet')
for m in re.finditer(r'^fn (\S+) ?\(a S, b S\) S = (?:BinaryOp|CompareOp)', src, re.M):
    op = m[1]
    for v, b in (('wide', 'ctl'), ('shared', 'one'), ('audio', 'mod')):
        x, y = 'aud("x")', '%s("b", 0.5, 3.0, 2.0)' % b
        if op == 'pow': x = '(aud("x") abs + 0.1)'
        if op in INTOPS: x, y = '(%s * 1000.0 |> i32)' % x, '(%s i32)' % y
        add('operators', 'binary ' + op, v, ('%s(%s, %s)' % (op, x, y) if op.isidentifier() else '(%s %s %s)' % (x, op, y)) + ' f32 |> outlet')
for c in ('i32', 'i64', 'f32', 'f64'): add('operators', 'cast ' + c, 'wide', '(aud("x") * 100.0) %s f32 outlet' % c)
add('operators', 'select2', 'wide', 'select2(aud("t") > 0.0, aud("a"), ctl("b", 0.0, 1.0, 0.5)) outlet')
add('operators', 'select', 'wide', 'select(ctl("t", 0.0, 2.0, 1.0) i32, [aud("a"), aud("b") * 0.5, aud("a") * 0.1]) outlet')

# by hand: what takes a buffer, an axis or a function
H = lambda m, u, b: add(m, u, 'wide', b + ' |> outlet')
for ip in ('none', 'linear', 'cubic', 'lagrange', 'sinc'):
    I = 'Interpolation.' + ip
    H('buffers', 'osc fixed freq ' + ip, 'let b = bufferVar(); osc(b, 440.0, 0.0, 1024, 10, %s) * aud("x")' % I)
    H('buffers', 'osc ' + ip, 'let b = bufferVar(); osc(b, ctl("fm", 50.0, 5000.0, 440.0), 0.0, 1024, 10, %s)' % I)
    H('buffers', 'osc pm ' + ip, 'let b = bufferVar(); osc(b, ctl("fm", 50.0, 5000.0, 440.0), aud("pm"), 1024, 10, %s)' % I)
    H('buffers', 'buffer vread ' + ip, 'let b = bufferVar(); b vread(aud("i") * 100.0 + 200.0, %s)' % I)
    H('buffers', 'bank vread ' + ip, 'let k = sampleBankVar(); let h = k lookup(60.0, 100.0); h vread(aud("i") * 100.0 + 200.0, %s)' % I)
    H('delays', 'delay vread ' + ip, 'let d = delayVar(2000.0); d <- aud("x"); d vread(ctl("n", 10.0, 1000.0, 99.5), %s)' % I)
H('buffers', 'buffer read', 'let b = bufferVar(); b read(3) * aud("x")')
H('buffers', 'buffer write', 'let b = bufferVar(); b write(aud("x"), phasor(1.0) * 100.0)')
H('buffers', 'buffer length', 'let b = bufferVar(); (b length) f32 * aud("x")')
H('buffers', 'bank lookup per channel', 'let k = sampleBankVar(); let h = k lookup(ctl("p", 0.0, 127.0, 60.0), 100.0); h rootKey f32')
H('buffers', 'bank loopPhasor', 'let k = sampleBankVar(); let h = k lookup(60.0, 100.0); h loopPhasor(ctl("r", 0.5, 2.0, 1.0), 1.0) f32')
H('delays', 'delay read', 'let d = delayVar(); d <- aud("x"); d read(7)')
two = '[aud("x"), aud("y")]'
for u, b in {
 'at number': 'aud("x") at(one("i", 0.0, 3.0, 1.0) i32)', 'at index per channel': 'aud("x") at(ctl("i", 0.0, 3.0, 1.0) i32)',
 'put': 'aud("x") put(one("i", 0.0, 3.0, 1.0) i32, 0.5)', 'take': 'aud("x") take(2)', 'drop': 'aud("x") drop(1)',
 'stride': 'aud("x") stride(2)', 'stutter': 'aud("x") stutter(2)', 'ncyc': 'aud("x") ncyc(2)',
 'slice': 'aud("x") slice(0, 2)', 'slice by a signal': 'aud("x") slice(one("o", 0.0, 3.0, 1.0) i32, 2)',
 'rotate': 'aud("x") rotate(1)', 'rotate by a signal': 'aud("x") rotate(one("r", 0.0, 3.0, 1.0) i32)', 'reverse': 'aud("x") reverse',
 'transpose': two + ' stack transpose', 'join': two + ' join', 'stack': two + ' stack',
 'sum': 'aud("x") sum', 'product': 'aud("x") product', 'minOf': 'aud("x") minOf', 'maxOf': 'aud("x") maxOf',
 'sum along an axis': two + ' stack sum(0)', 'scan': 'aud("x") scan(BinaryOp.add)'}.items(): H('axis operations', u, b)
for u, b in {
 'if_': 'let x = aud("x"); if_(lfsaw(13.0) > 0.0, fn() S { x tanh }, fn() S { x * 0.1 })',
 'switch': 'let x = aud("x"); switch((lfsaw(13.0) + 1.0) |> i32, [fn() S { x }, fn() S { x sin }])',
 'for_': 'let x = aud("x"); for_("k", 4, fn(k S) S { x * (k f32) })',
 'pause': 'let x = ctl("f", 50.0, 5000.0, 440.0); fsinosc(11.0) max0 pause(fn() S { sinosc(x) })',
 'pull': 'let x = aud("x"); fsinosc(11.0) max0 pull(0.0, fn() S { x tanh })',
 'spectralChain': 'spectralChain(aud("x"), 256, 128, fn(f S) S { specPolar(f specMag, f specPhase) })',
 'chain (onepole)': 'aud("x") chain(4, fn(y S) S { y onepole(0.5) })',
 'doneWhen': 'let x = aud("x"); x doneWhen(x sum > 100.0)'}.items(): H('control flow', u, b)
for n in ('biquad', 'biquad2'): H('filters', n, 'aud("x") %s(lpfCoeffs(ctl("f", 50.0, 5000.0, 440.0)))' % n)
for n in ('seq', 'iseq'): H('common_ugens', n + ' (fixed pattern)', '%s(aud("t"), [1.0, 2.0, 3.0] vec, 3)' % n)
for u, b in {'frand': 'frand(0.0, 1.0, C())', 'irand': 'irand(0, 9, C()) f32', 'urand': 'urand(C())', 'birand': 'birand(C())',
             'rand64': '(rand64(C()) >>> 40) f32', 'sharedIn': 'sharedIn(0) * aud("x")'}.items(): H('random and shared', u, b)

os.makedirs(OUT, exist_ok=True)
man = []
for k, (mod, u, v, b) in enumerate(entries):
    nm = 'e%04d' % k
    open('%s/%s.x' % (OUT, nm), 'w').write(PRE + 'dumpCorpus([("%s", fn() S { %s })]);\n' % (nm, b))
    man.append(dict(id=nm, module=mod, ugen=u, variant=v, body=b))
json.dump(man, open(OUT + '/manifest.json', 'w'), indent=0)
print(len(man), 'defs,', len({(e['module'], e['ugen']) for e in man}), 'ugens')
