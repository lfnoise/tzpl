-- Each channel of a signal is on its own: a function of signals of n
-- channels against the same function made n times, of one channel each.
--
-- Each def outputs the difference, which is 0 (forms_equiv --zero, which
-- also gives every buffer and sample bank content). The channel count is
-- the argument `chans`: the defs are built with the count written in
-- (SYNTHC_CORPUS_MODE=compile) and as a general body (compilesym), at
-- SYNTHC_ARGS channels. run_channels_test.sh runs it.

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.strings.*;

let N = match (getEnv("SYNTHC_ARGS")) { some(v): match (parseInt(v)) { some(n): n; none: 2; }; none: 2; };
fn C() Dim = arg("chans", N);
fn number() S = (fill(chansShape(C()), 1.0) scan(BinaryOp.add)) - 1.0;    -- channel c is c

-- The def's inputs. Every inlet made is a port, with a signal of its own in
-- the test driver, so each is made once and shared by the two sides.
var `inputs [String: S] = [:];
fn input(name String, make () S) S {
	var m [String: S] = `inputs;
	match (m[name]) {
		some(s): s;
		none: { let s = make(); m[name] = s; s }
	}
}
fn x() S = input("x", fn() S { inlet(FLOAT32, 1, "x") });
fn ctl() S = input("k", fn() S { control("k", lspec(0.5, 2.0, 1.0)) });
fn aud() S = input("m", fn() S { inlet(FLOAT32, 1, "m") });
fn atInit() S = input("i", fn() S { 1.0 + 0.5 * urand(1, Rate.init) });

var cases [(String, GraphFn)] = [];
fn add(name String, body GraphFn) Void {
	cases push!((name, fn() S {
		var `inputs [String: S] = [:];
		body()
	}));
}

-- A value that differs by channel: lo + c * step, as it is ("const"), times
-- a number drawn when the node is made ("init"), times a control, or moving
-- at audio rate within the range it is given.
fn vary(v S, how String) S {
	if (how == "const") { return v; }
	if (how == "init") { return v * atInit(); }
	if (how == "ctl") { return v * ctl(); }
	v * (1.0 + 0.2 * aud()) |> max(0.0005) |> min(400.0)
}
fn wide(lo Float, step Float, how String = "const") S = (number() * step + lo) vary(how);
fn one(c Int, lo Float, step Float, how String = "const") S = (c toFloat * step + lo) asSignal vary(how);

type Fn1 = (S, S) S;
fn each(name String, lo Float, step Float, f Fn1, hows [String] = ["const", "ctl", "aud"]) Void {
	for (how : hows) {
		add("%^_%^" fmt(name, how), fn() S {
			let w = f(x() * wide(1.0, 0.2), wide(lo, step, how));
			var v [S] = [];
			for (c : (0..N - 1)) { v push!(f(x() * one(c, 1.0, 0.2), one(c, lo, step, how))); }
			(w - v join) f32 outlet
		});
	}
}
fn interpName(i Interpolation) String = match (i) {
	none: "none"; linear: "linear"; cubic: "cubic"; lagrange: "lagrange"; sinc: "sinc";
};
let interps = [Interpolation.none, Interpolation.linear, Interpolation.cubic, Interpolation.lagrange, Interpolation.sinc];

---------------------------------------------------------------------------
-- Buffers. One buffer per def, read by the wide form and the single ones.

fn eachB(name String, lo Float, step Float, f (BufferVar, S, S) S, hows [String] = ["const", "ctl", "aud"]) Void {
	for (how : hows) {
		add("%^_%^" fmt(name, how), fn() S {
			let b = bufferVar();
			let w = f(b, x() * wide(1.0, 0.2), wide(lo, step, how));
			var v [S] = [];
			for (c : (0..N - 1)) { v push!(f(b, x() * one(c, 1.0, 0.2), one(c, lo, step, how))); }
			(w - v join) f32 outlet
		});
	}
}
for (ip : interps) {
	let nm = ip interpName;
	eachB("buf_vread_" $ nm, 100.0, 11.3, fn(b BufferVar, x S, p S) S { b vread(p + 40.0 * x, ip) });
	eachB("osc_" $ nm, 200.0, 61.0, fn(b BufferVar, x S, p S) S { b osc(p, 0, 512, 8, ip) });
	-- (without interpolation a place between two samples may round to either
	-- of them, in a vector and alone: no audio-rate case)
	let hows = nm == "none" ? ["const", "ctl"] : ["const", "ctl", "aud"];
	eachB("osc_pm_" $ nm, 200.0, 61.0, fn(b BufferVar, x S, p S) S { b osc(p, x, 512, 8, ip) }, hows);
	-- each channel of the read is a channel of the buffer, at its own place
	add("buf_chans_" $ nm, fn() S {
		let b = bufferVar();
		let w = b vread(wide(100.0, 11.3), ip, C(), 1);
		var v [S] = [];
		for (c : (0..N - 1)) { v push!(b vread(one(c, 100.0, 11.3), ip, 1, c + 1)); }
		(w - v join) f32 outlet
	});
	-- channels of shape [2, 1] lie on the first axis: [2, chans]
	add("buf_axis_" $ nm, fn() S {
		let b = bufferVar();
		let w = b vread(wide(100.0, 11.3), ip, [2, 1], 1);
		var v [S] = [];
		for (m : (0..1)) { for (c : (0..N - 1)) { v push!(b vread(one(c, 100.0, 11.3), ip, 1, m + 1)); } }
		(w reshape(shape([C() * 2])) - v join) f32 outlet
	});
	add("buf_place_" $ nm, fn() S {
		let b = bufferVar();
		let w = b vread(50.5 + 30.0 * x(), ip, C());
		var v [S] = [];
		for (c : (0..N - 1)) { v push!(b vread(50.5 + 30.0 * x(), ip, 1, c)); }
		(w - v join) f32 outlet
	});
}
-- places down the rows against channels along them
add("buf_grid", fn() S {
	let b = bufferVar();
	let w = b vread(wide(100.0, 11.3) reshape(shape([C(), 1 asDim])), Interpolation.linear, 2);
	var v [S] = [];
	for (c : (0..N - 1)) { for (k : (0..1)) { v push!(b vread(one(c, 100.0, 11.3), Interpolation.linear, 1, k)); } }
	(w reshape(shape([C() * 2])) - v join) f32 outlet
});
-- a column of buffer channels at one place
add("buf_read_column", fn() S {
	let b = bufferVar();
	let w = b read(77, [C(), 1 asDim]);
	var v [S] = [];
	for (c : (0..N - 1)) { v push!(b read(77, 1, c)); }
	(w reshape(shape([C()])) - v join) f32 outlet
});
add("buf_read", fn() S {
	let b = bufferVar();
	let w = b read(77, C());
	var v [S] = [];
	for (c : (0..N - 1)) { v push!(b read(77, 1, c)); }
	(w - v join) f32 outlet
});
-- a write's value is what it writes, and what a read then finds there
add("buf_write_value", fn() S {
	let b = bufferVar();
	let v = x() * wide(1.0, 0.2);
	(b write(v, phasor(100.0) * 64.0) - v) f32 outlet
});
add("buf_write_read", fn() S {
	let b = bufferVar();
	let n = delayVar();
	n <- (n(1) + 1) i32 % 64;
	let v = x() * wide(1.0, 0.2);
	b write(v, n(1));
	-- 64 samples later, about to be written over
	let d = delayVar();
	d <- v;
	let seen = delayVar();
	seen <- min(seen(1) + 1.0, 100.0);
	let got = b vread((n(1) + 1) i32 % 64, Interpolation.none, C());
	((got - d(63)) * (seen(1) > 70.0)) f32 outlet
});

---------------------------------------------------------------------------
-- Sample banks: pitch per channel is a lookup per channel.

fn eachK(name String, f (BankSample, S) S) Void {
	add("bank_%^" fmt(name), fn() S {
		let k = sampleBankVar();
		let w = f(k lookup(wide(50.0, 3.0), ctl()), x() * wide(1.0, 0.2));
		var v [S] = [];
		for (c : (0..N - 1)) { v push!(f(k lookup(one(c, 50.0, 3.0), ctl()), x() * one(c, 1.0, 0.2))); }
		(w - v join) f32 outlet
	});
	-- in a voice, where a lookup is made at each note
	add("bank_voice_%^" fmt(name), fn() S {
		let k = sampleBankVar();
		let (xw, pw) = (x() * wide(1.0, 0.2), wide(50.0, 3.0));
		var xs [S] = [];
		var ps [S] = [];
		for (c : (0..N - 1)) { xs push!(x() * one(c, 1.0, 0.2)); ps push!(one(c, 50.0, 3.0)); }
		voicer(3, fn() S {
			let vel = noteParam("vel", lspec(0.0, 127.0, 64.0));
			var v [S] = [];
			var c = 0;
			while (c < N) { v push!(f(k lookup(ps[c], vel), xs[c])); c = c + 1; }
			f(k lookup(pw, vel), xw) - v join
		}) sum(0) f32 outlet
	});
}
eachK("rootKey", fn(h BankSample, x S) S { h rootKey });
eachK("meta", fn(h BankSample, x S) S { h sampleRate * 0.001 + h length * 0.01 + h loopStart + h loopEnd * 0.01 + h hasLoop });
eachK("read", fn(h BankSample, x S) S { h read(33) });
eachK("vread", fn(h BankSample, x S) S { h vread(200.0 + 50.0 * x, Interpolation.linear) });
eachK("loop", fn(h BankSample, x S) S { h vread(h loopPhasor(1.5 + x, 1.0), Interpolation.cubic) });
-- one sample's channels down the first axis, places along the second
add("bank_axis", fn() S {
	let h = sampleBankVar() lookup(ctl() * 50.0, ctl());
	let w = h vread(wide(200.0, 37.0) + 50.0 * x(), Interpolation.linear, [2, 1]);
	var v [S] = [];
	for (m : (0..1)) { for (c : (0..N - 1)) { v push!(h vread(one(c, 200.0, 37.0) + 50.0 * x(), Interpolation.linear, 1, m)); } }
	(w reshape(shape([C() * 2])) - v join) f32 outlet
});

---------------------------------------------------------------------------
-- Delays: times and initial values by channel

for (ip : interps) {
	let nm = ip interpName;
	each("comb_" $ nm, 0.002, 0.0011, fn(x S, p S) S { x comb(p, 0.03, 0.1, ip) });
	each("alpas_" $ nm, 0.002, 0.0011, fn(x S, p S) S { x alpas(p, 0.03, 0.1, ip) });
}
-- the longest the line must be is itself a signal; it is fixed (a constant
-- or known when the node is made)
each("combn", 0.002, 0.0011, fn(x S, p S) S { x combn(p, 0.1) }, ["const", "init"]);
each("alpasn", 0.002, 0.0011, fn(x S, p S) S { x alpasn(p, 0.1) }, ["const", "init"]);
each("z1_init", 0.2, 0.1, fn(x S, p S) S { x z1(p) });

---------------------------------------------------------------------------
-- The rest

each("fadeout", 0.01, 0.003, fn(x S, p S) S { x fadeout(p, 0.02) });
each("trDiv", 1.0, 1.0, fn(x S, p S) S { x trDiv(p + 0.25, 0) }, ["const", "ctl"]);
each("isuni", 0.2, 0.3, fn(x S, p S) S { x * p isuni + p isbi * 0.5 });
each("zap", 0.2, 0.3, fn(x S, p S) S { (x * p) zapgremlins });
add("pan_const", fn() S {
	let [l, r] = x() pan(0.5);
	let [a, b] = x() pan(0.5 asSignal * (ctl() |> max(1.0) |> min(1.0)));
	([l - a, r - b] join) * wide(1.0, 0.2) reshape(shape([C(), 1 asDim])) |> f32 outlet
});
for (k : [2, 3, 4]) {
	add("stride_%^" fmt(k), fn() S {
		let w = (x() * wide(1.0, 0.2)) stride(k);
		var v [S] = [];
		var c = 0;
		while (c < N) { v push!(x() * one(c, 1.0, 0.2)); c = c + k; }
		(w - v join) f32 outlet
	});
}
-- Several elements of a delayed row replaced at once, read at the same
-- places: the reads see the state before any of the writes.
add("put_row", fn() S {
	let idx = (number() i32 * 3 + (x() * 100.0) i32) % 7;       -- places that collide
	fn step(plain Bool) S {
		let d = delayVar() init(1, fill(chansShape(8), 0.0));
		let v = x() * wide(1.0, 0.2);
		let got = d(1) at(idx);
		let next = d(1) put(idx, v);
		(plain ? next + 0.0 * x() : next) write(d);
		got
	}
	(step(false) - step(true)) f32 outlet
});

match (getEnv("CHANNELS_SHARD")) {
	some(s): {
		let p = s split("/");
		let (k, m) = (p[0] parseInt unwrap, p[1] parseInt unwrap);
		var mine [(String, GraphFn)] = [];
		var i = 0;
		while (i < cases length) { if (i % m == k) { mine push!(cases[i]); } i = i + 1; }
		dumpCorpus(mine);
	}
	none: { println("CASES %^" fmt(cases length)); dumpCorpus(cases); }
}
