-- Defs with instantiation arguments (`arg`, dims.x): sizes that are not
-- known until a node is made. The analysis runs on symbolic sizes: the dump
-- shows each def's arguments, the conditions its sizes recorded (COND), and
-- symbolic shapes on ports, nodes, loops and delays.
-- Code: the elementwise ones and those with state (delays, recurrences,
-- random draws) compile to a general body, which run_dim_bodies_test.sh
-- compares with the same def at sizes written in (modes compilesym and
-- compile with SYNTHC_ARGS). The plain compiling modes of the corpus pass
-- over all of them.
-- (devplans/DYNAMIC_DIMS_DESIGN.md, steps 2 to 4.)

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;
import effects.*;

fn fspec() ControlSpec = espec(20.0, 20000.0, 440.0);
fn dspec() ControlSpec = lspec(0.0, 8.0, 2.0);
fn N() Dim = arg("chans", 2);
fn mat() Shape = matrix(arg("outs", 2), arg("ins", 2));

dumpCorpus([
	-- elementwise, with per-channel and shared parameters
	("shpN", fn() S { let n = N(); inlet(FLOAT32, n, "in") * control("drive", dspec(), n) |> tanh |> outlet }),
	("lpfN", fn() S { let n = N(); inlet(FLOAT32, n, "in") lpf(control("freq", fspec(), n)) outlet }),
	("lpfShared", fn() S { inlet(FLOAT32, N(), "in") lpf(control("freq", fspec())) outlet }),
	("gainN", fn() S { inlet(FLOAT32, N(), "in") * control("gain", dspec()) |> tanh |> outlet }),
	("chainN", fn() S { let n = N(); let x = inlet(FLOAT32, n, "in"); let y = x * control("a", dspec(), n) |> tanh; (y * y + x) * control("g", dspec()) |> outlet }),
	("castN", fn() S { ((inlet(FLOAT32, N(), "in") f64) sin) f32 |> outlet }),
	("twoOut", fn() S { let x = inlet(FLOAT32, N(), "in"); x tanh outlet("a"); (x * [1.0, 0.5] vec) sin outlet("b") }),
	-- state: a phase, a one-sample recurrence, a delay line, random draws
	("sinN", fn() S { sinosc(control("freq", fspec(), N())) outlet }),
	("d1N", fn() S { let x = inlet(FLOAT32, N()); let d = delayVar(); d init(1, 0.0); let r = d read(1); d write(x * 0.5 + r); (x * 0.5 + r) tanh |> outlet }),
	("combN", fn() S { let n = N(); inlet(FLOAT32, n, "in") combl(control("dt", lspec(0.001, 0.1, 0.01), n), 0.1, 1.0) outlet }),
	("noiseN", fn() S { white(N()) * control("amp", dspec()) |> outlet }),
	-- more state (step 4): a ring of fixed length, its initial values, an
	-- initial value narrower than the delay, a delay narrower than the loop
	-- that reads it, a delay of a fixed count in a loop over the argument,
	-- a delay written a block at a time, state at block rate, feedback
	("fir3", fn() S { let x = inlet(FLOAT32, N(), "in"); let d = delayVar(); d write(x); x + d read(1) * 0.5 + d read(2) * 0.25 + d read(3) * 0.125 |> outlet }),
	("firInit", fn() S { let x = inlet(FLOAT32, N(), "in"); let d = delayVar(); d init(1, 0.3); d init(2, -0.2); d write(x); x + d read(1) * 0.5 + d read(2) * 0.25 |> outlet }),
	("initVec", fn() S { let x = inlet(FLOAT32, N() multipleOf(2), "in"); let d = delayVar(); d init(1, [0.7, -0.3] vec); let r = d read(1); d write(x * 0.5 + r * 0.25); r outlet }),
	("narrowFir", fn() S { let b = inlet(FLOAT32, arg("ins", 2), "b"); let d = delayVar(); d write(b); inlet(FLOAT32, mat(), "m") * (d read(2) + d read(3)) |> outlet }),
	("num3fir", fn() S { let b = inlet(FLOAT32, 3, "b"); let d = delayVar(); d write(b); inlet(FLOAT32, N() multipleOf(3), "in") * (d read(2) + d read(3)) |> outlet }),
	("chorN", fn() S { inlet(FLOAT32, N(), "in") chorus outlet }),
	("echoN", fn() S { inlet(FLOAT32, N(), "in") echo outlet }),
	("lagN", fn() S { let n = N(); inlet(FLOAT32, n, "in") * (control("g", dspec(), n) lag(0.05)) |> outlet }),
	("fbN", fn() S { let n = N(); let x = inlet(FLOAT32, n, "in"); let d = delayVar(); d init(1, 0.0); let y = (x + d read(1) * control("fb", lspec(0.0, 0.9, 0.5), n)) tanh; d write(y); y outlet }),
	("noiseRow", fn() S { inlet(FLOAT32, mat(), "m") * white(arg("ins", 2)) |> outlet }),
	("dustN", fn() S { dust(control("dens", lspec(1.0, 1000.0, 100.0)), N()) outlet }),
	("bufN", fn() S { let b = bufferVar(); b vread((control("rate", lspec(0.1, 1.0, 0.3), N()) lfsaw) * 100.0, Interpolation.cubic) outlet }),
	-- every channel to one
	("mixN", fn() S { inlet(FLOAT32, N(), "in") * control("gain", dspec(), N()) |> sum |> outlet }),
	-- broadcasting: the lcm, reduced once the def says the count is even
	("vec2", fn() S { inlet(FLOAT32, N(), "in") * [1.0, 1.01] vec |> outlet }),
	("vec2even", fn() S { inlet(FLOAT32, N() multipleOf(2), "in") * [1.0, 1.01] vec |> outlet }),
	("twoArgs", fn() S { inlet(FLOAT32, arg("a", 2), "x") * inlet(FLOAT32, arg("b", 2), "y") |> outlet }),
	("outer", fn() S { inlet(FLOAT32, [arg("outs", 2), 1 asDim], "a") * inlet(FLOAT32, arg("ins", 2), "b") |> outlet }),
	("vec3", fn() S { inlet(FLOAT32, N(), "in") * [1.0, 1.01, 1.02] vec |> tanh |> outlet }),
	-- a matrix against a row of its columns, and against a column of its rows
	("matRow", fn() S { inlet(FLOAT32, mat(), "m") * inlet(FLOAT32, arg("ins", 2), "b") |> tanh |> outlet }),
	("matCol", fn() S { inlet(FLOAT32, mat(), "m") * inlet(FLOAT32, [arg("outs", 2), 1 asDim], "c") |> tanh |> outlet }),
	-- arithmetic on sizes: half as many out, twice as many in, two arguments
	("pairSum", fn() S { inlet(FLOAT32, N(), "in") reshape([-1, 2]) sum(1) outlet }),
	("ringPairs", fn() S { let n = N(); inlet(FLOAT32, n * 2, "in") reshape([-1, 2]) * (inlet(FLOAT32, n, "mod") reshape([-1, 1])) |> outlet }),
	("matrixMix", fn() S { (inlet(FLOAT32, mat(), "m") * inlet(FLOAT32, arg("ins", 2), "in")) sum(1) outlet }),
	-- operations along an axis
	("take2", fn() S { inlet(FLOAT32, N(), "in") take(2) outlet }),
	("drop1", fn() S { inlet(FLOAT32, N(), "in") drop(1) outlet }),
	("rev", fn() S { inlet(FLOAT32, N(), "in") reverse outlet }),
	("stut", fn() S { inlet(FLOAT32, N(), "in") stutter(2) outlet }),
	("scanN", fn() S { inlet(FLOAT32, N(), "in") scan(BinaryOp.add) outlet }),
	("at0", fn() S { inlet(FLOAT32, N(), "in") at(0) outlet }),
	("atSig", fn() S { inlet(FLOAT32, N(), "in") at(control("ix", lspec(0.0, 8.0, 0.0)) i32) outlet }),
	("rot", fn() S { inlet(FLOAT32, N(), "in") rotate(control("k", lspec(0.0, 8.0, 0.0)) i32) outlet }),
	("joinNN", fn() S { let n = N(); [inlet(FLOAT32, n, "a"), inlet(FLOAT32, n, "b")] join outlet }),
	("stackNN", fn() S { let n = N(); [inlet(FLOAT32, n, "a"), inlet(FLOAT32, n, "b")] stack outlet }),
	("joinAB", fn() S { [inlet(FLOAT32, arg("a", 2), "x"), inlet(FLOAT32, arg("b", 2), "y")] join outlet }),
	("stackAB", fn() S { [inlet(FLOAT32, arg("a", 2), "x"), inlet(FLOAT32, arg("b", 2), "y")] stack outlet }),
	("transp", fn() S { inlet(FLOAT32, mat(), "m") transpose outlet }),
	("rowSums", fn() S { inlet(FLOAT32, mat(), "m") sum(0) outlet }),
	-- control flow, a voicer and a spectral chain over a symbolic width
	("ifN", fn() S { let x = inlet(FLOAT32, N(), "in"); if_(control("on", dspec()) > 0.5, fn() S { x tanh }, fn() S { x * 0.5 }) outlet }),
	("selN", fn() S { let x = inlet(FLOAT32, N(), "in"); select2(x > 0.1, x sin, x * 0.5) outlet }),
	("voiceN", fn() S { let n = N(); voicer(4, fn() S { sinosc(noteParam("freq", fspec()) * control("ratio", lspec(0.5, 2.0, 1.0), n)) * gate() }) sum(0) outlet }),
	("specN", fn() S { inlet(FLOAT32, N(), "in") spectralChain(64, 16, fn(f S) S { f }) outlet }),
]);
