#!/usr/bin/env python3
"""Generate lang/modules/ugenlib/ugens.x: the ugen library's entries for the
signal functions of common_ugens.x, effects.x and instruments.x, from their
signatures, and its whole defs (the fx* effects and the instrument voicers).

    python3 tools/ugenlib/gen_manifest.py            # write the file
    python3 tools/ugenlib/gen_manifest.py --check    # exit 1 if it differs

The rules, applied to each function that returns a signal (S, a tuple of
them, or a known [S]):
  - A parameter that is an AsShape is the def's `chans` argument; one with
    a Rate default keeps its default; a Float, Int or AsConstantSignal (which
    cannot take a signal) keeps its default (a function where one has none
    is left out). An Interpolation is
    left out (the delays, with a def per kind, are in manifest.x).
  - The first parameter is a plain inlet (a signal), unless it is a
    parameter by nature (a frequency, a density, a probability, the start
    of a line). A later parameter typed S is an inlet too (a trigger, a
    reset, a second signal). Every other parameter is a control, with a
    spec from the table below; its init is the function's default when it
    has one. A maximum delay (MAX_DELAY) is an init-only control.
  - Overloads with the same parameter names are one ugen. A ugen whose name
    is already taken (by an operator, a filter, a delay, or another
    overload) is named <name>_<number of parameters>.

Whole defs: each fx* graph function of effects.x (tagged fx) and each
instrument factory of instruments.x (fn name(maxVoices Int = ...) () S, made
with its default voices, tagged note) is registered as it is.

What is not covered: functions that take a buffer, a sample bank, a delay
variable or a function, the seq family (a pattern has its own shape), and
instruments.x's note-parameter helpers.
"""
import math, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MODS = os.path.join(ROOT, 'lang', 'modules')
OUT = os.path.join(MODS, 'ugenlib', 'ugens.x')
WRAP_OUT = os.path.join(MODS, 'ugenlib', 'wrappers.x')

# Names manifest.x already defines (operators, filters, delays): a ugen of
# the same name is numbered.
TAKEN = set('''neg abs sign floor ceil trunc round sqrt cbrt log log2 log10 log1p exp exp2 exp10 expm1
sin cos tan asin acos atan sinh cosh tanh asinh acosh atanh sinpi cospi tanpi lgamma tgamma erf erfc
add sub mul div mod min max pow atan2 hypot copysign
lpf hpf rlpf rhpf bpf brf apf lowShelf highShelf peakEQ lpf2 hpf2 rlpf2 rhpf2 apf2 crossover ring pling
combn alpasn delayn combl alpasl delayl combc alpasc delayc combLagrange alpasLagrange delayLagrange
combSinc alpasSinc delaySinc'''.split())

SKIP = set('''chain pull pause osc comb combl combc combn alpas alpasl alpasc alpasn delayn delayc apverb
seq iseq panfun rpanfun panfuns init mouseButton biquad biquad2
noteFreq noteAmp notePitch noteVel'''.split())

# a first parameter that is a parameter, not a signal input (unless typed S)
NOT_INLET_FIRST = re.compile(r'^(fm|freq|density|prob|lo|dur|a)$')
# first parameters named `a` that are signals (binary math on two signals)
A_IS_SIGNAL = set('smoothAdjustment smoothMin smoothMax ring1 ring2 ring3 ring4 sumsq sqsum difsq sqdif absdif'.split())
# parameters that are inlets whatever their type
INLET = {('drywet', 'wet'), ('ring1', 'b'), ('ring2', 'b'), ('ring3', 'b'), ('ring4', 'b'), ('sumsq', 'b'),
         ('sqsum', 'b'), ('difsq', 'b'), ('sqdif', 'b'), ('absdif', 'b'), ('smoothAdjustment', 'b'),
         ('smoothMin', 'b'), ('smoothMax', 'b'), ('trCount', 'reset')}
# parameters typed S that are controls
CONTROL = {('pan', 'pos'), ('apStage', 'c')}
MAX_DELAY = {'maxDelaySec', 'maxTime', 'maxSpread', 'windowSec'}

# Output names, for what returns more than one signal.
OUTS = {'svf': ['lp', 'hp', 'bp', 'notch'], 'pan': ['left', 'right']}

TIME = ('e', 0.001, 10.0, 0.1)
# (kind, lo, hi, init) by parameter name; kind l = linear, e = exponential
SPECS = [
    (r'^(fm|freq|root|minFreq|maxFreq)$', ('e', 0.01, 20000.0, 440.0)),
    (r'^(pm|shift)$', ('l', 0.0, 1.0, 0.0)),
    (r'^(pwm)$', ('l', 0.0, 1.0, 0.5)),
    (r'^(rq)$', ('e', 0.01, 2.0, 0.7071)),
    (r'^(t|u|d|dur|rise|fall|atk|rel|dcy|riseT|fallT|atkT|lagTime|fadeinTime|sustainTime|fadeoutTime)$', TIME),
    (r'^(decayTime)$', ('l', -30.0, 30.0, 1.0)),
    (r'^(delaySec|time|times|timeL|timeR)$', ('l', 0.0, 10.0, 0.2)),
    (r'^(maxDelaySec|maxTime|maxSpread|windowSec)$', ('l', 0.0, 10.0, 0.2)),
    (r'^(density|rate|grainRate|speed)$', ('e', 0.01, 1000.0, 10.0)),
    (r'^(prob|m|depth|fb|damp|tone|level|pos|vowel|angle|spread|sharpness|gains)$', ('l', 0.0, 1.0, 0.5)),
    (r'^(threshDb|ceilDb)$', ('l', -90.0, 0.0, -20.0)),
    (r'^(db|gainDb|makeupDb|driveDb)$', ('l', -48.0, 48.0, 0.0)),
    (r'^(ratio)$', ('e', 1.0, 20.0, 4.0)),
    (r'^(bits)$', ('l', 1.0, 24.0, 8.0)),
    (r'^(rateHz)$', ('e', 20.0, 96000.0, 8000.0)),
    (r'^(semitones|pitch)$', ('l', -24.0, 24.0, 0.0)),
    (r'^(numHarmonics)$', ('l', 1.0, 200.0, 10.0)),
    (r'^(freqScale)$', ('e', 0.5, 16.0, 2.0)),
    (r'^(sens)$', ('l', 0.0, 20.0, 4.0)),
    (r'^(typ)$', ('l', 0.0, 3.0, 0.0)),
]
# (function, parameter) -> spec, before the table
OVER = {
    **{(f, p): ('l', -10.0, 10.0, v) for f in ('clip', 'wrap', 'fold') for p, v in (('a', -1.0), ('b', 1.0))},
    **{(f, 'a'): ('l', 0.0, 10.0, 1.0) for f in ('clip0', 'wrap0', 'fold0', 'clip2', 'wrap2', 'fold2')},
    ('excess', 'b'): ('l', 0.0, 10.0, 1.0),
    ('lin', 'm'): ('l', -10.0, 10.0, 1.0), ('lin', 'b'): ('l', -10.0, 10.0, 0.0),
    ('axb', 'a'): ('l', -10.0, 10.0, 1.0), ('axb', 'b'): ('l', -10.0, 10.0, 0.0),
    **{(f, p): ('l', -10.0, 10.0, v) for f in ('unilin', 'lerp', 'bilin', 'linuni', 'linbi')
       for p, v in (('a', 0.0), ('b', 1.0))},
    **{(f, p): ('e', 0.01, 20000.0, v) for f in ('uniexp', 'biexp', 'expuni', 'expbi', 'exprand', 'mouseXExp', 'mouseYExp')
       for p, v in (('a', 20.0), ('b', 20000.0), ('lo', 20.0), ('hi', 20000.0))},
    **{('linlin', p): ('l', -10.0, 10.0, v) for p, v in (('a', -1.0), ('b', 1.0), ('c', 0.0), ('d', 1.0))},
    **{('linexp', p): s for p, s in (('a', ('l', -10.0, 10.0, -1.0)), ('b', ('l', -10.0, 10.0, 1.0)),
                                     ('c', ('e', 0.01, 20000.0, 20.0)), ('d', ('e', 0.01, 20000.0, 20000.0)))},
    **{('explin', p): s for p, s in (('a', ('e', 0.01, 20000.0, 20.0)), ('b', ('e', 0.01, 20000.0, 20000.0)),
                                     ('c', ('l', -10.0, 10.0, 0.0)), ('d', ('l', -10.0, 10.0, 1.0)))},
    **{('expexp', p): ('e', 0.01, 20000.0, v) for p, v in (('a', 20.0), ('b', 20000.0), ('c', 20.0), ('d', 20000.0))},
    **{(f, 'p'): ('e', 0.1, 10.0, 1.0) for f in ('warp_pow', 'warp_pow_r', 'swarp_pow', 'swarp_pow_r')},
    **{(f, 'w'): ('l', 0.0, 1.0, 0.5) for f in ('bwarp', 'bswarp', 'warp', 'swarp')},
    ('invert', 'a'): ('l', -10.0, 10.0, 0.0), ('invert', 'b'): ('l', -10.0, 10.0, 0.0),
    ('chebyv', 'n'): ('l', 0.0, 32.0, 2.0), ('spow', 'y'): ('e', 0.1, 10.0, 2.0),
    **{(f, 'k'): ('e', 0.001, 10.0, 0.1) for f in ('smoothAdjustment', 'smoothMin', 'smoothMax')},
    ('divz', 'denom'): ('l', -10.0, 10.0, 1.0), ('divz', 'otherwise'): ('l', -10.0, 10.0, 0.0),
    ('vca', 'a'): ('l', 0.0, 1.0, 1.0), ('scaleneg', 'a'): ('l', -10.0, 10.0, 1.0),
    ('scalepos', 'a'): ('l', -10.0, 10.0, 1.0),
    ('scalenegpos', 'a'): ('l', -10.0, 10.0, 1.0), ('scalenegpos', 'b'): ('l', -10.0, 10.0, 1.0),
    **{(f, 'a'): ('l', -1.0, 1.0, 0.0) for f in ('above', 'below', 'absabove', 'absbelow')},
    ('decayCoeff', 'amp'): ('e', 0.0001, 1.0, 0.001),
    ('trDiv', 'n'): ('l', 1.0, 64.0, 2.0), ('trDiv', 'offset'): ('l', 0.0, 64.0, 0.0),
    ('burst', 'n'): ('l', 1.0, 64.0, 4.0), ('burst', 'w'): ('l', 0.0, 1.0, 0.5),
    ('susrel', 's'): ('l', 0.0, 1.0, 0.7), ('susrel', 'r'): TIME,
    ('linen', 'rise'): TIME, ('linen', 'fall'): TIME,
    ('asr', 'a'): TIME, ('asr', 's'): ('l', 0.0, 1.0, 0.7), ('asr', 'r'): TIME,
    ('adsr', 'a'): TIME, ('adsr', 'd'): TIME, ('adsr', 's'): ('l', 0.0, 1.0, 0.7), ('adsr', 'r'): TIME,
    ('leaky', 'a'): ('l', 0.0, 1.0, 0.999), ('onepole', 'a'): ('l', -1.0, 1.0, 0.5),
    ('onezero', 'a'): ('l', -1.0, 1.0, 0.5), ('leakdc', 'k'): ('l', 0.0, 1.0, 0.995),
    ('line', 'lo'): ('l', -10.0, 10.0, 0.0), ('line', 'hi'): ('l', -10.0, 10.0, 1.0), ('line', 'dur'): ('e', 0.001, 100.0, 1.0),
    ('xline', 'lo'): ('e', 0.01, 20000.0, 1.0), ('xline', 'hi'): ('e', 0.01, 20000.0, 1000.0),
    ('xline', 'dur'): ('e', 0.001, 100.0, 1.0), ('ramp', 'dur'): ('e', 0.001, 100.0, 1.0),
    ('exprand', 'a'): ('e', 0.01, 20000.0, 20.0), ('exprand', 'b'): ('e', 0.01, 20000.0, 20000.0),
    ('mouseX', 'lo'): ('l', -10.0, 10.0, 0.0), ('mouseX', 'hi'): ('l', -10.0, 10.0, 1.0),
    ('mouseY', 'lo'): ('l', -10.0, 10.0, 0.0), ('mouseY', 'hi'): ('l', -10.0, 10.0, 1.0),
    ('z1', 'i'): ('l', -1.0, 1.0, 0.0), ('apStage', 'c'): ('l', -1.0, 1.0, 0.0),
    ('pan', 'pos'): ('l', -1.0, 1.0, 0.0), ('wah', 'pos'): ('l', 0.0, 1.0, 0.5),
    ('multitap', 'times'): ('l', 0.0, 10.0, 0.25),
}


def generic_spec(init):
    if abs(init) <= 1.0:
        return ('l', -1.0, 1.0, init)
    m = 10.0 ** math.ceil(math.log10(abs(init)))
    return ('l', -m, m, init)


def spec_of(fn, p, dflt):
    s = OVER.get((fn, p))
    if s is None:
        for r, v in SPECS:
            if re.match(r, p):
                s = v
                break
    init = None
    if dflt is not None and re.match(r'^-?[0-9.]+(e-?[0-9]+)?$', dflt.strip()):
        init = float(dflt)
    if s is None:
        return generic_spec(init if init is not None else 0.0)
    kind, lo, hi, i = s
    if init is not None:
        i = init
        lo, hi = min(lo, i), max(hi, i)
    return (kind, lo, hi, i)


def fnum(x):
    r = repr(float(x))
    return r


def spec_text(s):
    kind, lo, hi, i = s
    return '%sspec(%s, %s, %s)' % (kind, fnum(lo), fnum(hi), fnum(i))


# --- parsing (as integration-tests/ugen_census/gen.py does) ---------------

def split_params(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([<{':
            d += 1
        if ch in ')]>}':
            d -= 1
        if ch == ',' and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return [p.strip() for p in out]


def parse(mod):
    src = re.sub(r'/\*.*?\*/', '', open(os.path.join(MODS, mod + '.x')).read(), flags=re.S)
    src = re.sub(r'--[^\n]*', '', src)
    for m in re.finditer(r'^fn (\w+)\s*\(', src, re.M):
        i = m.end()
        d = 1
        while d:
            d += {'(': 1, ')': -1}.get(src[i], 0)
            i += 1
        if re.match(r'\s*\(\)', src[i:]):
            yield m[1], [], 'fn'             # returns a function (an instrument factory)
            continue
        ret = re.match(r'\s*(\([^)]*\)|\[S\]|\w+)?\s*[={]', src[i:])
        ps = []
        for p in split_params(src[m.end():i - 1]):
            mm = re.match(r'(\w+)\s*([^=]*?)\s*(?:=\s*(.*))?$', p, re.S)
            ps.append((mm[1], mm[2].strip(), mm[3].strip() if mm[3] else None))
        yield m[1], ps, (ret[1] if ret else None) or ''


SIGTYPES = ('S', '', 'AsSignal')


# (name, number of parameters) that a signal never reaches: `x round` on an S
# resolves to the operator, not common_ugens' round(x)
SHADOWED = {('round', 1)}


def usable(name, ps, ret):
    if name.startswith('_') or name in SKIP or name.startswith('fx'):
        return False
    if (name, len(ps)) in SHADOWED:
        return False
    if ret == '[S]' and name not in OUTS:
        return False
    if ret.startswith('(') and name not in OUTS:
        return False
    if ret and ret not in ('S', '[S]') and not ret.startswith('('):
        return False
    for n, t, d in ps:
        if n == 'chans' and t == 'Int':
            return False                     # the AsShape overload is the one
        if t in SIGTYPES or 'AsShape' in t or (d and 'Rate' in d):
            continue
        if t in ('Float', 'Int', 'AsConstantSignal') and d is not None:
            continue
        return False                         # a buffer, a function, a Float with no default ...
    return True


def sig_rank(ps):
    # among overloads with the same parameter names, prefer the most general types
    return sum({'AsSignal': 2, 'S': 1, '': 2}.get(t, 0) for _, t, _ in ps)


def entry(fn, name, ps, ret):
    ports, args = [], []
    first = True
    for n, t, d in ps:
        if 'AsShape' in t:
            args.append('arg("chans", 1)')
            continue
        if d and 'Rate' in d:
            args.append(d)
            continue
        if t in ('Float', 'Int', 'AsConstantSignal'):
            args.append(d)                   # fixed at its default
            continue
        if (fn, n) in INLET:
            kind = 'sig'
        elif (fn, n) in CONTROL:
            kind = 'ctl'
        elif first:
            param = NOT_INLET_FIRST.match(n) and t != 'S' and fn not in A_IS_SIGNAL
            kind = 'ctl' if param else 'sig'
        elif t == 'S':
            kind = 'sig'
        else:
            kind = 'ctl'
        if kind == 'ctl' and n in MAX_DELAY:
            kind = 'init'
        first = False
        k = len(ports)
        if kind == 'sig':
            ports.append('sigPort("%s")' % n)
        else:
            ports.append('%sPort("%s", %s)' % ('init' if kind == 'init' else 'ctl', n, spec_text(spec_of(fn, n, d))))
        args.append('x[%d]' % k)
    call = '%s(%s)' % (fn, ', '.join(args))
    outs = OUTS.get(fn, ['out'])
    if ret.startswith('('):
        body = 'let r = %s; [%s]' % (call, ', '.join('r.%d' % i for i in range(len(outs))))
    elif ret == '[S]':
        body = call
    else:
        body = '[%s]' % call
    return ('    UEntry { "%s", [%s], [%s],\n             fn(x [S]) [S] { %s } },'
            % (name, ', '.join(ports), ', '.join('"%s"' % o for o in outs), body))


def wrapper(fn, name, ps, ret):
    """graphugens' wrapper of a generated entry: the function's name and its
    ports in order, as G-or-number arguments (a default kept); the shape of a
    source, if it has one, as a width (Int or Dim); fixed parameters gone."""
    params, args, has_shape, shape_dflt = [], [], False, None
    for n, t, d in ps:
        if 'AsShape' in t:
            has_shape, shape_dflt = True, d
            continue
        if (d and 'Rate' in d) or t in ('Float', 'Int', 'AsConstantSignal'):
            continue
        dv = ''
        if d is not None and re.match(r'^-?[0-9.]+(e-?[0-9]+)?$', d.strip()):
            dv = ' = %s' % fnum(d)
        params.append('%s AsG%s' % (n, dv))
        args.append('%s asG' % n)
    outs = OUTS.get(fn, ['out'])
    alist = '[%s]' % ', '.join(args) if args else '[G]()'
    if ret.startswith('('):
        rtype = '(%s)' % ', '.join(['G'] * len(outs))
        body = lambda w: '{ let o = libUgenOuts("u_%s", %s, %s, %d); (%s) }' % (
            name, alist, w, len(outs), ', '.join('o[%d]' % i for i in range(len(outs))))
    elif ret == '[S]':
        rtype = '[G]'
        body = lambda w: '= libUgenOuts("u_%s", %s, %s, %d);' % (name, alist, w, len(outs))
    else:
        rtype = 'G'
        body = lambda w: '= libUgen("u_%s", %s, %s);' % (name, alist, w)
    def sig(extra):
        ps2 = params + extra
        # a default may not come before a parameter without one
        return ', '.join(p if not extra else p.split(' = ')[0] for p in ps2) if extra else ', '.join(ps2)
    out = []
    if not has_shape:
        out.append('fn %s(%s) %s %s' % (fn, sig([]), rtype, body('1 asDim')))
    else:
        if shape_dflt is not None:
            out.append('fn %s(%s) %s %s' % (fn, sig([]), rtype, body('1 asDim')))
        out.append('fn %s(%s) %s %s' % (fn, sig(['shape Int']), rtype, body('shape asDim')))
        out.append('fn %s(%s) %s %s' % (fn, sig(['shape Dim']), rtype, body('shape')))
    return out


def generate_wrappers(items):
    head = '''-- ugenlib/wrappers.x -- GENERATED by tools/ugenlib/gen_manifest.py; do not edit.
-- graphugens' wrappers of the generated library entries (ugenlib/ugens.x):
-- each ugen of common_ugens.x, effects.x and instruments.x under its own
-- name and argument order, taking G or numbers and adding a u_ node, made
-- as wide as its arguments broadcast to (ugenlib/wrap.x). Import
-- graphugens, not this module.

import graphdef.*;
import ugenlib.wrap.*;

'''
    lines = []
    for fn, name, ps, ret in items:
        lines.extend(wrapper(fn, name, ps, ret))
    return head + '\n'.join(lines) + '\n'


def generate():
    groups = {}                 # name -> {param names: (ps, ret)}, in source order
    order = []
    for mod in ('common_ugens', 'effects', 'instruments'):
        for name, ps, ret in parse(mod):
            if not usable(name, ps, ret):
                continue
            key = tuple(n for n, _, _ in ps)
            g = groups.setdefault(name, {})
            if name not in order:
                order.append(name)
            if key not in g or sig_rank(ps) > sig_rank(g[key][0]):
                g[key] = (ps, ret)
    lines, taken = [], set(TAKEN)
    count = 0
    for name in order:
        overloads = sorted(groups[name].values(), key=lambda v: len(v[0]))
        for ps, ret in overloads:
            nm = name if name not in taken else '%s_%d' % (name, len(ps))
            if nm in taken:
                raise SystemExit('name clash: ' + nm)
            taken.add(nm)
            lines.append(entry(name, nm, ps, ret))
            WRAP_ITEMS.append((name, nm, ps, ret))
            count += 1
    wholes = []
    fx = re.findall(r'^fn (fx\w+)\(\) S\b', open(os.path.join(MODS, 'effects.x')).read(), re.M)
    for n in fx:
        wholes.append('    UWhole { "%s", %s, ["fx"] },' % (n, n))
    inst = re.findall(r'^fn (\w+)\(maxVoices Int = \w+\) \(\) S\b', open(os.path.join(MODS, 'instruments.x')).read(), re.M)
    for n in inst:
        wholes.append('    UWhole { "%s", %s(), ["note"] },' % (n, n))
    head = '''-- ugenlib/ugens.x -- GENERATED by tools/ugenlib/gen_manifest.py; do not edit.
-- The ugen library's entries for the signal functions of common_ugens.x,
-- effects.x and instruments.x (%d), from their signatures, and its whole
-- defs (%d); see the generator for the rules.
-- run_ugenlib_test.sh fails if this file differs from what the generator
-- writes.

import synthdef.*;
import common_ugens.*;
import effects.*;
import instruments.*;
import ugenlib.entry.*;

''' % (count, len(wholes))
    # in parts: one array of hundreds of closures overflows the VM's registers
    parts, k = [], 0
    for at in range(0, len(lines), 32):
        parts.append('fn _ugens%d() [UEntry] = [\n%s\n];\n' % (k, '\n'.join(lines[at:at + 32])))
        k += 1
    whole = ('fn ugenEntries() [UEntry] {\n    var es [UEntry] = [];\n'
             + ''.join('    es append!(_ugens%d());\n' % i for i in range(k)) + '    es\n}\n')
    return (head + '\n'.join(parts) + '\n' + whole + '\n-- Registered as they are.\nfn wholeEntries() [UWhole] = [\n'
            + '\n'.join(wholes) + '\n];\n')


WRAP_ITEMS = []

if __name__ == '__main__':
    files = [(OUT, generate())]
    files.append((WRAP_OUT, generate_wrappers(WRAP_ITEMS)))
    if '--check' in sys.argv:
        stale = [p for p, text in files if (open(p).read() if os.path.exists(p) else '') != text]
        for p in stale:
            print('%s differs from what tools/ugenlib/gen_manifest.py writes; run it' % os.path.relpath(p, ROOT))
        if stale:
            sys.exit(1)
        print('ugenlib/ugens.x and ugenlib/wrappers.x are up to date')
    else:
        for p, text in files:
            open(p, 'w').write(text)
            print('wrote %s' % p)
