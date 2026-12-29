-- Voicers whose voice count is an instantiation argument (`arg`), and what
-- a graph may do with the voicer's output: it is a signal of voices x
-- channels like any other whose size depends on an argument.
-- run_dim_bodies_test.sh builds each def's general body and the same def
-- with the numbers written in, and requires the same samples.
-- Arguments, in order: voices, chans.
-- (devplans/DYNAMIC_DIMS_DESIGN.md, step 7.)

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;

fn fspec() ControlSpec = espec(20.0, 20000.0, 440.0);
fn dspec() ControlSpec = lspec(0.0, 8.0, 2.0);
fn V() Dim = arg("voices", 4);
fn C() Dim = arg("chans", 2);
fn freq() S = noteParam("freq", fspec());
-- one voice: a sine, mono
fn tone() S = sinosc(freq()) * gate();

dumpCorpus([
	-- the count alone
	("vSum", fn() S { voicer(V(), fn() S { tone() }) sum(0) outlet }),
	("vOut", fn() S { voicer(V(), fn() S { tone() }) outlet }),
	("vStereo", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), 2)) * gate() }) sum(0) outlet }),
	("vThree", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), 3)) * gate() }) sum(0) outlet }),
	("vFilter", fn() S { voicer(V(), fn() S { lfsaw(freq()) lpf(control("cut", fspec())) * gate() }) sum(0) outlet }),
	("vNoise", fn() S { voicer(V(), fn() S { white() * gate() * noteParam("amp", dspec()) }) sum(0) outlet }),
	("vComb", fn() S { voicer(V(), fn() S { tone() combl(0.01, 0.01, 0.5) }) sum(0) outlet }),
	("vIf", fn() S { voicer(V(), fn() S { let x = tone(); if_(noteParam("mode", dspec()) > 0.5, fn() S { x tanh }, fn() S { x * 0.5 }) }) sum(0) outlet }),
	-- the voicer's output as a signal of `voices` channels
	("vGain", fn() S { voicer(V(), fn() S { tone() }) * control("level", dspec(), V()) |> sum(0) |> outlet }),
	("vPan", fn() S { let v = V(); voicer(v, fn() S { tone() }) reshape([-1, 1]) * control("pan", lspec(0.0, 1.0, 0.5), matrix(v, 2)) |> sum(0) |> outlet }),
	("vMax", fn() S { voicer(V(), fn() S { tone() }) max(0) outlet }),
	("vRev", fn() S { voicer(V(), fn() S { tone() }) reverse outlet }),
	("vFirst", fn() S { voicer(V(), fn() S { tone() }) at(0) outlet }),
	("vPost", fn() S { voicer(V(), fn() S { tone() }) lpf(control("cut", fspec(), V())) sum(0) outlet }),
	("vStereoGain", fn() S { let v = V(); voicer(v, fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), 2)) * gate() }) * control("level", dspec(), matrix(v, 1)) |> sum(0) |> outlet }),
	("vPairs", fn() S { voicer(V() multipleOf(2), fn() S { tone() }) reshape([-1, 2]) sum(0) outlet }),
	("vDouble", fn() S { voicer(V() * 2, fn() S { tone() }) sum(0) outlet }),
	-- voices by channels: both counts are arguments
	("vcSum", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() }) sum(0) outlet }),
	("vcOut", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() }) outlet }),
	("vcFilter", fn() S { let c = C(); voicer(V(), fn() S { lfsaw(freq() * control("ratio", lspec(0.5, 2.0, 1.0), c)) lpf(control("cut", fspec(), c)) * gate() }) sum(0) outlet }),
	("vcNoise", fn() S { voicer(V(), fn() S { white(C()) * gate() * noteParam("amp", dspec()) }) sum(0) outlet }),
	("vcComb", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() |> combl(0.01, 0.01, 0.5) }) sum(0) outlet }),
	("vcMix", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() }) sum(0) sum outlet }),
	("vcIn", fn() S { let c = C(); voicer(V(), fn() S { inlet(FLOAT32, c, "in") * gate() * noteParam("amp", dspec()) }) sum(0) outlet }),
	("vcGain", fn() S { let v = V(); voicer(v, fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() }) * control("level", dspec(), matrix(v, 1)) |> sum(0) |> outlet }),
	("vcFir", fn() S { voicer(V(), fn() S { let x = sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate(); let d = delayVar(); d write(x); x + d read(1) * 0.5 + d read(3) * 0.25 }) sum(0) outlet }),
	("vcLag", fn() S { let c = C(); voicer(V(), fn() S { sinosc(freq()) * gate() * (control("level", dspec(), c) lag(0.01)) }) sum(0) outlet }),
	("vcDone", fn() S { voicer(V(), fn() S { let e = gate() lag(0.01); sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * e doneWhen(e <= 0.001) }) sum(0) outlet }),
	("vcSel", fn() S { voicer(V(), fn() S { let x = sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate(); select2(x > 0.1, x sin, x * 0.5) }) sum(0) outlet }),
	-- a count of voices written as a number, channels an argument
	("fcSum", fn() S { voicer(4, fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() }) sum(0) outlet }),
	("fcComb", fn() S { voicer(3, fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), C())) * gate() |> combl(0.01, 0.01, 0.5) }) sum(0) outlet }),
	-- widths written as numbers that are not whole vectors, with state
	("vThreeComb", fn() S { voicer(V(), fn() S { sinosc(freq() * control("ratio", lspec(0.5, 2.0, 1.0), 3)) * gate() |> combl(0.01, 0.01, 0.5) }) sum(0) outlet }),
	("vFiveFilter", fn() S { voicer(V(), fn() S { lfsaw(freq() * control("ratio", lspec(0.5, 2.0, 1.0), 5)) lpf(control("cut", fspec())) * gate() }) sum(0) outlet }),
]);
