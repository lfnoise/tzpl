-- Channel counts that are not powers of two. A loop over 3 or more channels
-- runs as vectors of 4: a multiple of 4 directly, any other count with its
-- last vector padded (the storage holds whole vectors). An operand narrower
-- than the loop is read through its broadcast: a wrap of the channel index,
-- or a channel table where the broadcast is along another axis. The forms
-- equivalence test compares each of these with its serial form.

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;

fn fspec() ControlSpec = espec(20.0, 20000.0, 440.0);
fn dspec() ControlSpec = lspec(0.0, 8.0, 2.0);
fn dtSpec() ControlSpec = lspec(0.0, 1.0, 0.3);
fn ramp(k Int) [Float] { var a [Float] = []; for (i : (1..k)) { a push!(0.1 * i toFloat); } a }

var es [(String, GraphFn)] = [];

-- Elementwise work, state, delay lines, random draws and buffer reads.
fn core(n Int) Void {
	let tag = "_%^" fmt(n);
	es push!(("shp" $ tag, fn() S { inlet(FLOAT32, n, "in") * control("drive", dspec(), n) |> tanh |> outlet }));
	es push!(("lpf" $ tag, fn() S { inlet(FLOAT32, n, "in") lpf(control("freq", fspec(), n)) outlet }));
	es push!(("sin" $ tag, fn() S { sinosc(control("freq", fspec(), n)) outlet }));
	es push!(("mix" $ tag, fn() S { inlet(FLOAT32, n, "in") * control("gain", dspec(), n) |> tanh |> sum |> outlet }));
	es push!(("comb" $ tag, fn() S { inlet(FLOAT32, n, "in") combl(control("dt", lspec(0.001, 0.1, 0.01), n), 0.1, 1.0) outlet }));
	es push!(("noise" $ tag, fn() S { white(n) * control("amp", dspec(), n) |> tanh |> outlet }));
	es push!(("d1" $ tag, fn() S {
		let x = inlet(FLOAT32, n); let d = delayVar(); d init(1, 0.0);
		let r = d read(1); d write(x * 0.5 + r); (x * 0.5 + r) tanh |> outlet }));
	es push!(("rfb" $ tag, fn() S {
		let x = inlet(FLOAT32, n); let d = delayVar(); d init(3, 0.0);
		let r = d read(3); d write(x * 0.5 + r * 0.5 |> tanh); r |> outlet }));
	es push!(("vc" $ tag, fn() S { let x = inlet(FLOAT32, n); let d = delayVar(1.0); d write(x); let off = inlet(FLOAT32, n); d vread(off, Interpolation.cubic) |> outlet }));
	es push!(("cmp" $ tag, fn() S { let x = inlet(FLOAT32, n); select2(x > 0.1, x sin, x * 0.5 |> tanh) outlet }));
	es push!(("brd" $ tag, fn() S { let b = bufferVar(); let i = (control("rate", lspec(0.1, 1.0, 0.3), n) lfsaw) * 100.0; b vread(i, Interpolation.cubic) outlet }));
}

-- The rest of the vector forms: shared and constant operands, casts, ring
-- reads, the other interpolations, a buffer write.
fn more(n Int) Void {
	let tag = "_%^" fmt(n);
	es push!(("lpfshared" $ tag, fn() S { inlet(FLOAT32, n, "in") lpf(control("freq", fspec())) outlet }));
	es push!(("cst" $ tag, fn() S { (inlet(FLOAT32, n) * ramp(n) vec) sin + ramp(n) vec |> outlet }));
	es push!(("mono" $ tag, fn() S { (inlet(FLOAT32, 1) + ramp(n) vec) sin |> outlet }));
	es push!(("cast" $ tag, fn() S { ((inlet(FLOAT32, n) f64) sin) f32 |> outlet }));
	es push!(("srate" $ tag, fn() S { (inlet(FLOAT32, n) * fs()) sin |> outlet }));
	es push!(("r2" $ tag, fn() S {
		let x = inlet(FLOAT32, n); let d = delayVar(); d init(2, 0.0);
		let r = d read(2); d write(x sin); r |> outlet }));
	es push!(("vs" $ tag, fn() S { let x = inlet(FLOAT32, n); let d = delayVar(1.0); d write(x); let off = inlet(FLOAT32, n); d vread(off, Interpolation.sinc) |> outlet }));
	es push!(("vn" $ tag, fn() S { let x = inlet(FLOAT32, n); let d = delayVar(1.0); d write(x); let off = control("dt", dtSpec()); d vread(off, Interpolation.none) sin |> outlet }));
	es push!(("sc" $ tag, fn() S { let x = inlet(FLOAT32, n); let d = delayVar(1.0); d write(x); let off = control("dt", dtSpec()); d vread(off, Interpolation.cubic) |> outlet }));
	es push!(("bwr" $ tag, fn() S { let b = bufferVar(); let sig = (ramp(n) vec lfsaw) * 0.3; let idx = (0.1 lfsaw) * 100.0; b write(sig, idx); sig sin outlet }));
}

-- An operand of k channels in a loop of n: a constant, an input, a signal
-- with state, and a column against a matrix (not a wrap of the index).
fn narrow(n Int, k Int) Void {
	let tag = "_%^_%^" fmt(n, k);
	es push!(("bc" $ tag, fn() S { (inlet(FLOAT32, n) sin) * ramp(k) vec |> outlet }));
	es push!(("bi" $ tag, fn() S { (inlet(FLOAT32, n) sin) * inlet(FLOAT32, k, "m") |> outlet }));
	es push!(("bs" $ tag, fn() S { inlet(FLOAT32, n) * sinosc(control("freq", fspec(), k)) |> tanh |> outlet }));
	es push!(("bm" $ tag, fn() S {
		inlet(FLOAT32, matrix(k, n // k), "m") sin * tensor(matrix(k, 1), ramp(k)) + inlet(FLOAT32, matrix(k, 1), "c") |> outlet }));
}

for (n : [3, 5, 6, 11, 12]) { core(n); }
for (n : [6, 12]) { more(n); }
for (k : [2, 3]) { narrow(6, k); }
for (k : [2, 3, 4, 6]) { narrow(12, k); }
-- at powers of two: the column against a matrix, and the buffer write
narrow(8, 2);
narrow(8, 4);
more(8);

dumpCorpus(es);
