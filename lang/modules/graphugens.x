-- graphugens.x
-- The ugen library under the names of common_ugens.x, filters.x and
-- effects.x, for graph defs: a patch written for defSynth moves to defGraph
-- mostly by changing its imports.
--
--     import graphugens.*;
--
--     defGraph("wobble", fn() Void {
--         let rate = control("rate", 0.1, 20.0, 4.0);
--         let fc = sinosc(rate) * 600.0 + 900.0;
--         inlet("in", 2) rlpf(fc, 0.2) tanh * 0.5 |> outlet;
--     });
--
-- Each function adds a node of a library def (u_<name>, ugenlib/) and
-- returns its output as a G. Arguments are G (an inlet, a control, another
-- node's output) or numbers. A node is made as wide as its arguments
-- broadcast to, by synthc's rule: the least common multiple of their
-- widths, each repeating to fill it. A constant [a, b] is 2 wide, an inlet
-- or control is 1 wide unless given a width (inlet("in", 2)), and a node's
-- output is as wide as the node made it (a stereo effect: twice its input).
-- A noise source takes its width as `shape`: white(2).
--
-- What differs from synthdef: a G is a node's output, not an expression, so
-- there is no type inference, recurrence or delay to write by hand (use the
-- ugens: lag, onepole, comb, ...). A number fed to an input is fixed when
-- the graph def is defined. A maximum delay (maxDelayTime, maxTime) is an
-- init-only input: give it a number or an inlet, not a node's output.
--
-- Here: the operators (+ - * / % on G, and with numbers; neg; min, max, pow,
-- atan2, hypot, copysign; the unary math functions on a G), the filters, and
-- the delays (comb, alpas and delay with an Interpolation, and combn,
-- combl, combc, ...), and the buffer readers (osc, vread on a buffer of
-- the graph def). The rest of common_ugens.x, effects.x and
-- instruments.x is in ugenlib/wrappers.x (generated), exported from here.
-- The fx* effects and the instruments are whole defs: ugen("u_fxReverb",
-- ["in": x]); a sample player's bank binds to one of the graph def's:
-- ugen("u_smpPerc", ...) bind(sampleBank("kit")).

import audio_engine.*;
import graphdef.*;
import synthdef.{Interpolation};
import ugenlib.wrap.*;
import ugenlib.wrappers.*;
export graphdef.*;
export ugenlib.wrap.*;
export ugenlib.wrappers.*;

---------------------------------------------------------------------------
-- Operators

fn _bin(def String, a G, b G) G = libUgen("u_" $ def, [a, b]);

fn +(a G, b G) G = _bin("add", a, b);
fn +(a G, b AsGConst) G = _bin("add", a, b asG);
fn +(a AsGConst, b G) G = _bin("add", a asG, b);
fn -(a G, b G) G = _bin("sub", a, b);
fn -(a G, b AsGConst) G = _bin("sub", a, b asG);
fn -(a AsGConst, b G) G = _bin("sub", a asG, b);
fn *(a G, b G) G = _bin("mul", a, b);
fn *(a G, b AsGConst) G = _bin("mul", a, b asG);
fn *(a AsGConst, b G) G = _bin("mul", a asG, b);
fn /(a G, b G) G = _bin("div", a, b);
fn /(a G, b AsGConst) G = _bin("div", a, b asG);
fn /(a AsGConst, b G) G = _bin("div", a asG, b);
fn %(a G, b G) G = _bin("mod", a, b);
fn %(a G, b AsGConst) G = _bin("mod", a, b asG);
fn %(a AsGConst, b G) G = _bin("mod", a asG, b);

fn min(a G, b G) G = _bin("min", a, b);
fn min(a G, b AsGConst) G = _bin("min", a, b asG);
fn min(a AsGConst, b G) G = _bin("min", a asG, b);
fn max(a G, b G) G = _bin("max", a, b);
fn max(a G, b AsGConst) G = _bin("max", a, b asG);
fn max(a AsGConst, b G) G = _bin("max", a asG, b);
fn pow(a G, b G) G = _bin("pow", a, b);
fn pow(a G, b AsGConst) G = _bin("pow", a, b asG);
fn pow(a AsGConst, b G) G = _bin("pow", a asG, b);
fn atan2(a G, b G) G = _bin("atan2", a, b);
fn atan2(a G, b AsGConst) G = _bin("atan2", a, b asG);
fn atan2(a AsGConst, b G) G = _bin("atan2", a asG, b);
fn hypot(a G, b G) G = _bin("hypot", a, b);
fn hypot(a G, b AsGConst) G = _bin("hypot", a, b asG);
fn hypot(a AsGConst, b G) G = _bin("hypot", a asG, b);
fn copysign(a G, b G) G = _bin("copysign", a, b);
fn copysign(a G, b AsGConst) G = _bin("copysign", a, b asG);
fn copysign(a AsGConst, b G) G = _bin("copysign", a asG, b);

fn _un(def String, a G) G = libUgen("u_" $ def, [a]);

fn -(a G) G = _un("neg", a);
fn neg(a G) G = _un("neg", a);
fn abs(a G) G = _un("abs", a);
fn sign(a G) G = _un("sign", a);
fn floor(a G) G = _un("floor", a);
fn ceil(a G) G = _un("ceil", a);
fn trunc(a G) G = _un("trunc", a);
fn round(a G) G = _un("round", a);
fn sqrt(a G) G = _un("sqrt", a);
fn cbrt(a G) G = _un("cbrt", a);
fn log(a G) G = _un("log", a);
fn log2(a G) G = _un("log2", a);
fn log10(a G) G = _un("log10", a);
fn log1p(a G) G = _un("log1p", a);
fn exp(a G) G = _un("exp", a);
fn exp2(a G) G = _un("exp2", a);
fn exp10(a G) G = _un("exp10", a);
fn expm1(a G) G = _un("expm1", a);
fn sin(a G) G = _un("sin", a);
fn cos(a G) G = _un("cos", a);
fn tan(a G) G = _un("tan", a);
fn asin(a G) G = _un("asin", a);
fn acos(a G) G = _un("acos", a);
fn atan(a G) G = _un("atan", a);
fn sinh(a G) G = _un("sinh", a);
fn cosh(a G) G = _un("cosh", a);
fn tanh(a G) G = _un("tanh", a);
fn asinh(a G) G = _un("asinh", a);
fn acosh(a G) G = _un("acosh", a);
fn atanh(a G) G = _un("atanh", a);
fn sinpi(a G) G = _un("sinpi", a);
fn cospi(a G) G = _un("cospi", a);
fn tanpi(a G) G = _un("tanpi", a);
fn lgamma(a G) G = _un("lgamma", a);
fn tgamma(a G) G = _un("tgamma", a);
fn erf(a G) G = _un("erf", a);
fn erfc(a G) G = _un("erfc", a);

---------------------------------------------------------------------------
-- Filters (filters.x)

fn lpf(x AsG, freq AsG) G = libUgen("u_lpf", [x asG, freq asG]);
fn hpf(x AsG, freq AsG) G = libUgen("u_hpf", [x asG, freq asG]);
fn rlpf(x AsG, freq AsG, rq AsG) G = libUgen("u_rlpf", [x asG, freq asG, rq asG]);
fn rhpf(x AsG, freq AsG, rq AsG) G = libUgen("u_rhpf", [x asG, freq asG, rq asG]);
fn bpf(x AsG, freq AsG, bw AsG) G = libUgen("u_bpf", [x asG, freq asG, bw asG]);
fn brf(x AsG, freq AsG, bw AsG) G = libUgen("u_brf", [x asG, freq asG, bw asG]);
fn apf(x AsG, freq AsG, rq AsG) G = libUgen("u_apf", [x asG, freq asG, rq asG]);
fn lowShelf(x AsG, freq AsG, db AsG, rq AsG) G = libUgen("u_lowShelf", [x asG, freq asG, db asG, rq asG]);
fn highShelf(x AsG, freq AsG, db AsG, rq AsG) G = libUgen("u_highShelf", [x asG, freq asG, db asG, rq asG]);
fn peakEQ(x AsG, freq AsG, db AsG, bw AsG) G = libUgen("u_peakEQ", [x asG, freq asG, db asG, bw asG]);
fn lpf2(x AsG, freq AsG) G = libUgen("u_lpf2", [x asG, freq asG]);
fn hpf2(x AsG, freq AsG) G = libUgen("u_hpf2", [x asG, freq asG]);
fn rlpf2(x AsG, freq AsG, rq AsG) G = libUgen("u_rlpf2", [x asG, freq asG, rq asG]);
fn rhpf2(x AsG, freq AsG, rq AsG) G = libUgen("u_rhpf2", [x asG, freq asG, rq asG]);
fn apf2(x AsG, freq AsG, rq AsG) G = libUgen("u_apf2", [x asG, freq asG, rq asG]);
fn crossover(x AsG, freq AsG) (G, G) {
    let o = libUgenOuts("u_crossover", [x asG, freq asG], 1 asDim, 2);
    (o[0], o[1])
}
fn ring(x AsG, freq AsG, ringTime AsG) G = libUgen("u_ring", [x asG, freq asG, ringTime asG]);
fn pling(x AsG, freq AsG, atkTime AsG, dcyTime AsG) G =
    libUgen("u_pling", [x asG, freq asG, atkTime asG, dcyTime asG]);

---------------------------------------------------------------------------
-- Delays. Times are in seconds. maxDelayTime sizes the ring, so it is
-- init-only: a number or an inlet. Without interpolation the delay time is
-- fixed too (init-only), and a comb or all-pass sizes its ring from it.

fn _kind(interp Interpolation) String = match (interp) {
    none: "n";
    linear: "l";
    cubic: "c";
    lagrange: "Lagrange";
    sinc: "Sinc";
};

fn comb(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG, interp Interpolation = Interpolation.lagrange) G =
    interp == Interpolation.none ? combn(x, delayTime, decayTime)
    : libUgen("u_comb" $ (interp _kind), [x asG, delayTime asG, maxDelayTime asG, decayTime asG]);
fn alpas(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG, interp Interpolation = Interpolation.lagrange) G =
    interp == Interpolation.none ? alpasn(x, delayTime, decayTime)
    : libUgen("u_alpas" $ (interp _kind), [x asG, delayTime asG, maxDelayTime asG, decayTime asG]);
-- a plain delay line: x delayed by delayTime, read with `interp`
fn delay(x AsG, delayTime AsG, maxDelayTime AsG, interp Interpolation = Interpolation.cubic) G =
    libUgen("u_delay" $ (interp _kind), [x asG, delayTime asG, maxDelayTime asG]);

fn combn(x AsG, delayTime AsG, decayTime AsG) G = libUgen("u_combn", [x asG, delayTime asG, decayTime asG]);
fn combl(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG) G = comb(x, delayTime, maxDelayTime, decayTime, Interpolation.linear);
fn combc(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG) G = comb(x, delayTime, maxDelayTime, decayTime, Interpolation.cubic);
fn alpasn(x AsG, delayTime AsG, decayTime AsG) G = libUgen("u_alpasn", [x asG, delayTime asG, decayTime asG]);
fn alpasl(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG) G = alpas(x, delayTime, maxDelayTime, decayTime, Interpolation.linear);
fn alpasc(x AsG, delayTime AsG, maxDelayTime AsG, decayTime AsG) G = alpas(x, delayTime, maxDelayTime, decayTime, Interpolation.cubic);
fn delayn(x AsG, delayTime AsG, maxDelayTime AsG) G = delay(x, delayTime, maxDelayTime, Interpolation.none);
fn delayl(x AsG, delayTime AsG, maxDelayTime AsG) G = delay(x, delayTime, maxDelayTime, Interpolation.linear);
fn delayc(x AsG, delayTime AsG, maxDelayTime AsG) G = delay(x, delayTime, maxDelayTime, Interpolation.cubic);

---------------------------------------------------------------------------
-- Buffers. b is a buffer of the graph def (buffer("name"), graphdef.x):
-- load it through the graph def's node, loadBuffer(id, k, path) for the
-- k-th buffer made. Several readers can share one.

-- A wavetable oscillator (common_ugens' osc) on a bank made by
-- wavetables.x, at its default table size and count.
fn osc(b GBuffer, fm AsG, pm AsG = 0.0) G = libUgen("u_osc", [fm asG, pm asG]) bind(b);

-- Channel 0 of b at frame index (wrapping at the buffer's length), read
-- with none, linear or cubic interpolation (there are no library defs for
-- lagrange and sinc).
fn vread(b GBuffer, index AsG, interp Interpolation = Interpolation.cubic) G {
    let sfx = match (interp) { none: "N"; linear: "L"; cubic: ""; lagrange: "Lagrange"; sinc: "Sinc"; };
    libUgen("u_bufRd" $ sfx, [index asG]) bind(b)
}
