-- ugenlib/manifest.x
-- The ugen library's manifest: one entry per ugen that the library ships as
-- a precompiled def, so a graph def (graphdef.x) can patch it on a platform
-- with no compiler.
--
-- An entry names the ugen, its input ports in order, its output names, and
-- a body that applies the ugen to its inputs. ugenlib/gen.x wraps each entry
-- in a graph function and defines it as u_<name> (audio_engine's
-- libraryDefPrefix). Every port of a library def is `chans` channels wide
-- (an argument of the def, default 1); the engine broadcasts a narrower
-- source into a wider input, so a 1-channel frequency can feed a 2-channel
-- filter.
--
-- A port is a plain inlet (a signal, read every sample), a control (an
-- inlet with a spec), or an init-only control (synthdef's initControl: read
-- once, when the node is made, from newNode's initial values; setting or
-- connecting it later refuses the bundle). Give a parameter a spec: what depends only on controls
-- is computed in a parameter group, once per change, and since generated
-- plugins report constant outputs, a parameter fed by another library node
-- that does not move costs nothing per sample. A plain inlet is computed
-- every sample whatever feeds it.
--
-- Here: the f32 unary and binary primitive ops, filters.x, and the comb,
-- all-pass and plain delays (one def per interpolation kind, their maximum
-- delay time init-only). ugenlib/ugens.x, generated from the signatures of
-- common_ugens.x, effects.x and instruments.x by tools/ugenlib/gen_manifest.py,
-- has the rest, and the whole defs (the fx* effects and the instruments).

import synthdef.*;
import filters.*;
import common_ugens.*;
import ugenlib.entry.*;
import ugenlib.ugens.*;

-- The name an op's def takes: its enum case ("UnaryOp.sin" -> "sin").
fn opName(full String) String {
    let parts = full split(".");
    parts[parts length - 1]
}

-- The f32 unary ops (the integer and bit ops wait for typed ports).
let libUnaryOps = [
    UnaryOp.neg, UnaryOp.abs, UnaryOp.sign,
    UnaryOp.floor, UnaryOp.ceil, UnaryOp.trunc, UnaryOp.round,
    UnaryOp.sqrt, UnaryOp.cbrt,
    UnaryOp.log, UnaryOp.log2, UnaryOp.log10, UnaryOp.log1p,
    UnaryOp.exp, UnaryOp.exp2, UnaryOp.exp10, UnaryOp.expm1,
    UnaryOp.sin, UnaryOp.cos, UnaryOp.tan,
    UnaryOp.asin, UnaryOp.acos, UnaryOp.atan,
    UnaryOp.sinh, UnaryOp.cosh, UnaryOp.tanh,
    UnaryOp.asinh, UnaryOp.acosh, UnaryOp.atanh,
    UnaryOp.sinpi, UnaryOp.cospi, UnaryOp.tanpi,
    UnaryOp.lgamma, UnaryOp.tgamma,
    UnaryOp.erf, UnaryOp.erfc,
];

-- The f32 binary ops.
let libBinaryOps = [
    BinaryOp.add, BinaryOp.sub, BinaryOp.mul, BinaryOp.div, BinaryOp.mod,
    BinaryOp.min, BinaryOp.max,
    BinaryOp.pow, BinaryOp.atan2, BinaryOp.hypot, BinaryOp.copysign,
];

fn unaryEntry(op UnaryOp) UEntry =
    UEntry { op toString opName, [sigPort("in")], ["out"], fn(x [S]) [S] { [unaryOp(op, x[0])] } };

fn binaryEntry(op BinaryOp) UEntry =
    UEntry { op toString opName, [sigPort("a"), sigPort("b")], ["out"],
             fn(x [S]) [S] { [binaryOp(op, x[0], x[1])] } };

-- Parameter specs shared by the filters.
let freqSpec = espec(10.0, 20000.0, 1000.0);
let rqSpec = espec(0.01, 2.0, 0.7071);
let bwSpec = espec(0.01, 8.0, 1.0);
let dbSpec = lspec(-48.0, 48.0, 0.0);
let timeSpec = espec(0.001, 30.0, 1.0);

fn _in() UPort = sigPort("in");
fn _fc() UPort = ctlPort("freq", freqSpec);

fn filterEntries() [UEntry] = [
    UEntry { "lpf", [_in(), _fc()], ["out"], fn(x [S]) [S] { [x[0] lpf(x[1])] } },
    UEntry { "hpf", [_in(), _fc()], ["out"], fn(x [S]) [S] { [x[0] hpf(x[1])] } },
    UEntry { "rlpf", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] rlpf(x[1], x[2])] } },
    UEntry { "rhpf", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] rhpf(x[1], x[2])] } },
    UEntry { "bpf", [_in(), _fc(), ctlPort("bw", bwSpec)], ["out"],
             fn(x [S]) [S] { [x[0] bpf(x[1], x[2])] } },
    UEntry { "brf", [_in(), _fc(), ctlPort("bw", bwSpec)], ["out"],
             fn(x [S]) [S] { [x[0] brf(x[1], x[2])] } },
    UEntry { "apf", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] apf(x[1], x[2])] } },
    UEntry { "lowShelf", [_in(), _fc(), ctlPort("db", dbSpec), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] lowShelf(x[1], x[2], x[3])] } },
    UEntry { "highShelf", [_in(), _fc(), ctlPort("db", dbSpec), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] highShelf(x[1], x[2], x[3])] } },
    UEntry { "peakEQ", [_in(), _fc(), ctlPort("db", dbSpec), ctlPort("bw", bwSpec)], ["out"],
             fn(x [S]) [S] { [x[0] peakEQ(x[1], x[2], x[3])] } },
    UEntry { "lpf2", [_in(), _fc()], ["out"], fn(x [S]) [S] { [x[0] lpf2(x[1])] } },
    UEntry { "hpf2", [_in(), _fc()], ["out"], fn(x [S]) [S] { [x[0] hpf2(x[1])] } },
    UEntry { "rlpf2", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] rlpf2(x[1], x[2])] } },
    UEntry { "rhpf2", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] rhpf2(x[1], x[2])] } },
    UEntry { "apf2", [_in(), _fc(), ctlPort("rq", rqSpec)], ["out"],
             fn(x [S]) [S] { [x[0] apf2(x[1], x[2])] } },
    UEntry { "crossover", [_in(), _fc()], ["lo", "hi"],
             fn(x [S]) [S] { let (lo, hi) = x[0] crossover(x[1]); [lo, hi] } },
    UEntry { "ring", [_in(), _fc(), ctlPort("ringTime", timeSpec)], ["out"],
             fn(x [S]) [S] { [x[0] ring(x[1], x[2])] } },
    UEntry { "pling", [_in(), _fc(), ctlPort("atkTime", espec(0.001, 30.0, 0.01)),
                       ctlPort("dcyTime", timeSpec)], ["out"],
             fn(x [S]) [S] { [x[0] pling(x[1], x[2], x[3])] } },
];

-- Delays. Times are in seconds. The ring is sized from maxDelayTime, so it
-- is init-only; the delay and decay times are controls, computed every
-- sample while patched from a moving signal (a chorus's LFO). The kinds
-- without interpolation read a fixed delay, so their delay time is
-- init-only too (and a comb or all-pass sizes its ring from it).
let delayTimeSpec = lspec(0.0, 10.0, 0.2);
let decayTimeSpec = lspec(-30.0, 30.0, 1.0);

-- The interpolating kinds, with the suffix their defs take.
let delayKinds = [
    (Interpolation.linear, "l"), (Interpolation.cubic, "c"),
    (Interpolation.lagrange, "Lagrange"), (Interpolation.sinc, "Sinc"),
];

-- x delayed by t seconds, read with `interp`, from a ring of maxT seconds
fn _delayLine(x S, t S, maxT S, interp Interpolation) S {
    let y = delayVar(maxT * fs());
    y <- x;
    y(t * fs(), interp)
}

-- The comb, all-pass and plain delay of one interpolating kind.
fn _delayKindEntries(k Interpolation, sfx String) [UEntry] {
    let dt = ctlPort("delayTime", delayTimeSpec);
    let maxT = initPort("maxDelayTime", delayTimeSpec);
    let decay = ctlPort("decayTime", decayTimeSpec);
    [
        UEntry { "comb" $ sfx, [_in(), dt, maxT, decay], ["out"],
                 fn(x [S]) [S] { [x[0] comb(x[1], x[2], x[3], k)] } },
        UEntry { "alpas" $ sfx, [_in(), dt, maxT, decay], ["out"],
                 fn(x [S]) [S] { [x[0] alpas(x[1], x[2], x[3], k)] } },
        UEntry { "delay" $ sfx, [_in(), dt, maxT], ["out"],
                 fn(x [S]) [S] { [x[0] _delayLine(x[1], x[2], k)] } },
    ]
}

fn delayEntries() [UEntry] {
    let dtInit = initPort("delayTime", delayTimeSpec);
    let maxT = initPort("maxDelayTime", delayTimeSpec);
    let decay = ctlPort("decayTime", decayTimeSpec);
    var es [UEntry] = [
        UEntry { "combn", [_in(), dtInit, decay], ["out"],
                 fn(x [S]) [S] { [x[0] combn(x[1], x[2])] } },
        UEntry { "alpasn", [_in(), dtInit, decay], ["out"],
                 fn(x [S]) [S] { [x[0] alpasn(x[1], x[2])] } },
        UEntry { "delayn", [_in(), dtInit, maxT], ["out"],
                 fn(x [S]) [S] { [x[0] delayn(x[1], x[2])] } },
    ];
    for (kd : delayKinds) { es append!(_delayKindEntries(kd.0, kd.1)); }
    es
}

-- Buffer readers: each def has one buffer (0), which a graph def binds to
-- one of its own (graphdef.x's buffer / bind). osc reads a wavetable bank
-- from wavetables.x (its default table size and count); bufRd reads
-- channel 0 at a frame index (cubic, L linear, N nearest; f32, as every
-- library output is), wrapping at the
-- buffer's length.
fn bufferEntries() [UEntry] {
    let pm = ctlPort("pm", lspec(0.0, 1.0, 0.0));
    let index = sigPort("index");
    [
        UEntry { "osc", [ctlPort("fm", espec(0.01, 20000.0, 440.0)), pm], ["out"],
                 fn(x [S]) [S] { [bufferVar() osc(x[0], x[1])] } },
        UEntry { "bufRd", [index], ["out"],
                 fn(x [S]) [S] { [bufferVar() vread(x[0], Interpolation.cubic) f32] } },
        UEntry { "bufRdL", [index], ["out"],
                 fn(x [S]) [S] { [bufferVar() vread(x[0], Interpolation.linear) f32] } },
        UEntry { "bufRdN", [index], ["out"],
                 fn(x [S]) [S] { [bufferVar() vread(x[0], Interpolation.none) f32] } },
    ]
}

-- Every entry of the library.
fn libraryEntries() [UEntry] {
    var es [UEntry] = [];
    for (op : libUnaryOps) { es push!(unaryEntry(op)); }
    for (op : libBinaryOps) { es push!(binaryEntry(op)); }
    es append!(filterEntries());
    es append!(delayEntries());
    es append!(bufferEntries());
    es append!(ugenEntries());
    es
}
