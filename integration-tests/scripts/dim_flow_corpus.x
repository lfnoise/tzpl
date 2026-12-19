-- Control flow (`if_`, `switch`, `for_`, `pause`) and `spectralChain` over
-- sizes that are instantiation arguments (`arg`), in a root graph and in a
-- voice. run_dim_bodies_test.sh builds each def's general body and the same
-- def with the numbers written in, and requires the same samples.
-- Arguments, in order: chans, voices.
-- (devplans/DYNAMIC_DIMS_DESIGN.md, step 8.)

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;

fn fspec() ControlSpec = espec(20.0, 20000.0, 440.0);
fn dspec() ControlSpec = lspec(0.0, 8.0, 2.0);
-- (the test runs a fifth of a second: the tests and gates change within it)
fn rspec() ControlSpec = lspec(0.5, 2.0, 1.0);
fn C() Dim = arg("chans", 2);
fn V() Dim = arg("voices", 4);
fn freq() S = noteParam("freq", fspec());
-- `chans` saws at rates set per channel
fn saws() S = lfsaw(110.0 * control("ratio", rspec(), C()));
-- one voice of `chans` channels
fn tones() S = sinosc(freq() * control("ratio", rspec(), C())) * gate();

dumpCorpus([
	-- if_: the branches' results have the argument's count
	("ifN", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x * 0.5 }, fn() S { x * 0.1 }) outlet }),
	("ifOne", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x * 0.5 }) outlet }),
	("ifNest", fn() S { let x = saws(); let t = 13.0 lfsaw; if_(t > 0.0, fn() S { if_(t > 0.5, fn() S { x }, fn() S { x * 0.5 }) }, fn() S { x * 0.1 }) outlet }),
	("ifTwo", fn() S { let x = saws(); let a = if_(13.0 lfsaw > 0.0, fn() S { x }, fn() S { x * 0.0 }); let b = if_(29.0 lfsaw > 0.0, fn() S { x sin }, fn() S { x * 0.0 }); a + b |> outlet }),
	("ifIn", fn() S { let x = inlet(FLOAT32, C(), "in"); if_(13.0 lfsaw > 0.0, fn() S { x tanh }, fn() S { x * 0.1 }) outlet }),
	("ifCtl", fn() S { let x = saws(); let g = control("g", dspec(), C()); if_(13.0 lfsaw > 0.0, fn() S { x * g }, fn() S { x * 0.1 }) outlet }),
	("ifSum", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x * 0.5 }, fn() S { x * 0.1 }) sum outlet }),
	("ifWide", fn() S { let t = 13.0 lfsaw; if_(t > 0.0, fn() S { t * control("g", dspec(), C()) }, fn() S { t * 0.1 }) outlet }),
	-- state inside a branch: an oscillator, a filter, a delay line, noise
	("ifOsc", fn() S { if_(13.0 lfsaw > 0.0, fn() S { sinosc(440.0 * control("ratio", rspec(), C())) }, fn() S { saws() }) outlet }),
	("ifFilter", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x lpf(control("cut", fspec(), C())) }, fn() S { x * 0.1 }) outlet }),
	("ifComb", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x combl(0.01, 0.01, 0.5) }, fn() S { x * 0.1 }) outlet }),
	("ifNoise", fn() S { if_(13.0 lfsaw > 0.0, fn() S { white(C()) }, fn() S { saws() }) outlet }),
	("ifAxis", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x reverse }, fn() S { x * (x sum) }) outlet }),
	-- the library's stepped and interpolated noise: delay writes and random
	-- draws in a branch taken when any channel's phase wraps
	("lfn0", fn() S { let c = C(); lfnoise0(400.0 * control("ratio", rspec(), c), c) outlet }),
	("lfn1", fn() S { let c = C(); lfnoise1(400.0 * control("ratio", rspec(), c), c) outlet }),
	("lfn3", fn() S { let c = C(); lfnoise3(400.0 * control("ratio", rspec(), c), c) outlet }),
	("lfn0Shared", fn() S { lfnoise0(400.0 asSignal, C()) outlet }),
	-- a matrix of two arguments through a branch; branches of different widths
	("ifMat", fn() S { let x = inlet(FLOAT32, matrix(V(), C()), "in"); if_(13.0 lfsaw > 0.0, fn() S { x tanh }, fn() S { x * 0.1 }) sum(0) outlet }),
	("ifMixed", fn() S { let x = saws(); if_(13.0 lfsaw > 0.0, fn() S { x }, fn() S { x sum }) outlet }),
	-- a branch over the voices of a voicer's output
	("ifVoices", fn() S { let v = voicer(V(), fn() S { sinosc(freq()) * gate() }); if_(13.0 lfsaw > 0.0, fn() S { v * 0.5 }, fn() S { v reverse }) sum(0) outlet }),
	-- switch, for_
	("swN", fn() S { let x = saws(); switch((13.0 lfsaw + 1.0) * 1.5 |> i32, [fn() S { x * 0.5 }, fn() S { x sin }, fn() S { x * 0.1 }]) outlet }),
	("swFilter", fn() S { let x = saws(); switch((13.0 lfsaw + 1.0) |> i32, [fn() S { x lpf(control("cut", fspec())) }, fn() S { x hpf(control("cut2", fspec())) }]) outlet }),
	("forN", fn() S { let x = saws(); for_("k", 4, fn(k S) S { x * (k f32) }) outlet }),
	("forDelay", fn() S { let x = saws(); let d = delayVar(); d init(1, 0.0); for_("k", 3, fn(k S) S { let y = d read(1) * 0.5 + x; d write(y); y }) outlet }),
	("forSum", fn() S { let x = saws(); for_("k", 3, fn(k S) S { x + (k f32) }) sum outlet }),
	-- pause: the gated graph runs only while its gate is up
	("pauseN", fn() S { 11.0 fsinosc max0 pause(fn() S { sinosc(440.0 * control("ratio", rspec(), C())) * 0.1 }) outlet }),
	("pauseNest", fn() S { 11.0 fsinosc max0 pause(fn() S { 37.0 fsinosc max0 pause(fn() S { sinosc(440.0 * control("ratio", rspec(), C())) * 0.1 }) combn(0.01, 0.1) }) outlet }),
	("pauseTwo", fn() S { let a = 17.0 fsinosc max0 pause(fn() S { white(C()) * 0.1 }); let b = 23.0 fsinosc max0 pause(fn() S { saws() combn(0.01, 0.1) }); a + b |> outlet }),
	("pullN", fn() S { 11.0 fsinosc max0 pull(0.0, fn() S { saws() }) outlet }),
	-- in a voice of `chans` channels, with a voice count that is a number
	-- or an argument
	("vIfN", fn() S { voicer(4, fn() S { let x = tones(); if_(lfsaw(13.0) > 0.0, fn() S { x tanh }, fn() S { x * 0.5 }) }) sum(0) outlet }),
	("vvIfN", fn() S { voicer(V(), fn() S { let x = tones(); if_(lfsaw(13.0) > 0.0, fn() S { x tanh }, fn() S { x * 0.5 }) }) sum(0) outlet }),
	("vvIfFilter", fn() S { voicer(V(), fn() S { let x = tones(); if_(lfsaw(13.0) > 0.0, fn() S { x lpf(control("cut", fspec())) }, fn() S { x * 0.5 }) }) sum(0) outlet }),
	("vvPause", fn() S { voicer(V(), fn() S { (gate() * (lfsaw(13.0) > 0.0)) pause(fn() S { sinosc(freq() * control("ratio", rspec(), C())) }) }) sum(0) outlet }),
	("vvIfComb", fn() S { voicer(V(), fn() S { let x = tones(); if_(lfsaw(13.0) > 0.0, fn() S { x combl(0.01, 0.01, 0.5) }, fn() S { x * 0.5 }) }) sum(0) outlet }),
	("vvLfn", fn() S { voicer(V(), fn() S { let c = C(); lfnoise0(freq() * control("ratio", rspec(), c), c) * gate() }) sum(0) outlet }),
	("vvSpec", fn() S { voicer(V(), fn() S { spectralChain(tones(), 64, 16, fn(f S) S { f * 0.5 }) }) sum(0) outlet }),
	-- (the same result as vvSpec: run_dim_bodies_test.sh compares the two,
	-- which fails if the voices share a chain's state)
	("vvSpecOut", fn() S { spectralChain(voicer(V(), fn() S { tones() }), 64, 16, fn(f S) S { f * 0.5 }) sum(0) outlet }),
	("vSpec", fn() S { voicer(3, fn() S { spectralChain(tones(), 64, 16, fn(f S) S { f * 0.5 }) }) sum(0) outlet }),
	("vvSwitch", fn() S { voicer(V(), fn() S { let x = tones(); switch((lfsaw(13.0) + 1.0) * 1.5 |> i32, [fn() S { x }, fn() S { x sin }, fn() S { x * 0.5 }]) }) sum(0) outlet }),
	("vvFor", fn() S { voicer(V(), fn() S { let x = tones(); for_("k", 3, fn(k S) S { x * (k f32) }) }) sum(0) outlet }),
	-- spectralChain over `chans` channels
	("specId", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { f }) outlet }),
	("specScale", fn() S { spectralChain(saws(), 256, 64, fn(f S) S { f * 0.5 }) outlet }),
	("specIn", fn() S { spectralChain(inlet(FLOAT32, C(), "in"), 512, 256, fn(f S) S { f * control("g", dspec()) }) outlet }),
	("specMag", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { specComplex(f specMag, f specIm * 0.0) }) outlet }),
	("specPolar", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { specPolar(f specMag, f specPhase * 0.5) }) outlet }),
	("specBins", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { f * (specBins(256) < 20.0) }) outlet }),
	("specSum", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { f * 0.5 }) sum outlet }),
	("specVoices", fn() S { spectralChain(voicer(V(), fn() S { sinosc(freq()) * gate() }), 256, 128, fn(f S) S { f * 0.5 }) sum(0) outlet }),
	("specIf", fn() S { let t = 13.0 lfsaw; spectralChain(saws(), 256, 128, fn(f S) S { if_(t > 0.0, fn() S { f }, fn() S { f * 0.25 }) }) outlet }),
	("specZero", fn() S { spectralChain(saws(), 256, 128, fn(f S) S { 0.0 asSignal }) outlet }),
]);
