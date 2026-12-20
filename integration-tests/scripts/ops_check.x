-- Signal operators against the interpreter's own functions: sign, the bit
-- ops, the integer ops, bend, cmp, erf and gamma.
--
-- Each def outputs 1 where an operator differs from its reference and 0
-- where it agrees (forms_equiv --zero). The operands have an audio-rate 0
-- added, so that the plugin computes them; a "fold" def has constant
-- operands, which the compiler computes itself. A "vec" def has a sine in
-- the same loop, so that the loop runs 4 lanes at a time: the operators
-- alone are not enough work for the compiler to choose that.
-- OPS_SHARD=k/n builds every n-th def. run_ops_test.sh runs it.

import synthdef.*;
import synthc.compile.*;
import std.strings.*;

let A = [12, -7, 0, 1, -1, 255, 1 << 20, -(1 << 20)];
let B = [5, 3, 4, -2, 7, 0, 12, 33];
let P = [3, 5, 1, 2, 31, 4, 6, 33];             -- rotation amounts
let X = [0.3, -1.7, 2.5, 0.0, 4.2, -0.1, 7.75, -9.5];
let Y = [1.0, 0.7, 2.5, 3.0, 1.5, 0.25, 2.0, 4.0];
let G = [0.3, 1.7, 2.5, 1.0, 4.2, 0.1, 5.75, 3.5];   -- for gamma: positive

fn zero64() S = rand64() >>> 63 >>> 1;          -- 0, but not to the compiler
fn firstI(xs [Int], n Int) [Int] { var r [Int] = []; var i = 0; while (i < n) { r push!(xs[i]); i = i + 1; } r }
fn firstF(xs [Float], n Int) [Float] { var r [Float] = []; var i = 0; while (i < n) { r push!(xs[i]); i = i + 1; } r }

fn mapF(f (Float) Float, xs [Float]) [Float] { var r [Float] = []; for (x : xs) { r push!(f(x)); } r }
fn mapF(f (Float, Float) Float, xs [Float], ys [Float]) [Float] {
	var r [Float] = [];
	var i = 0;
	while (i < xs length) { r push!(f(xs[i], ys[i])); i = i + 1; }
	r
}

-- References.
fn bendRef(x Int, b Int) Int {
	if (b == 0) { return 0; }
	let m = ((x % (2 * b)) + 2 * b) % (2 * b);
	b - (b - m) abs
}
fn bendRef(x Float, b Float) Float { let m = x - 2.0 * b * (x / (2.0 * b)) floor; b - (b - m) abs }
fn modRef(a Int, b Int) Int { if (b == 0) { return 0; } let r = a % b; r < 0 ? r + b : r }
fn idivRef(a Int, b Int) Int = b == 0 ? 0 : a // b;
fn ceilRef(x Int) Int = x < 0 ? 0 : x bitCeil;

type I1 = (String, (S) S, (Int) Int);
type I2 = (String, (S, S) S, (Int, Int) Int, [Int]);
type F1 = (String, (S) S, (Float) Float, [Float]);
type F2 = (String, (S, S) S, (Float, Float) Float);

-- i64 operators whose value does not depend on the width of the type
let int1 [I1] = [("sign", fn(a S) S { a sign }, fn(a Int) Int { a sign })];
let int2 [I2] = [
	("idiv", fn(a S, b S) S { a // b }, fn(a Int, b Int) Int { idivRef(a, b) }, B),
	("gcd", fn(a S, b S) S { gcd(a, b) }, fn(a Int, b Int) Int { gcd(a, b) }, B),
	("lcm", fn(a S, b S) S { lcm(a, b) }, fn(a Int, b Int) Int { lcm(a, b) }, B),
	("cmp", fn(a S, b S) S { cmp(a, b) }, fn(a Int, b Int) Int { cmp(a, b) }, B),
	("bend", fn(a S, b S) S { bend(a, b) }, fn(a Int, b Int) Int { bendRef(a, b) }, [5, 3, 4, 2, 7, 0, 12, 33]),
	("mod", fn(a S, b S) S { a % b }, fn(a Int, b Int) Int { modRef(a, b) }, [5, 3, 4, 2, 7, 9, 12, 33]),
];
-- and those that do: checked here for i64, and below for i32
let bits1 [I1] = [
	("clz", fn(a S) S { a clz }, fn(a Int) Int { a clz }),
	("ctz", fn(a S) S { a ctz }, fn(a Int) Int { a ctz }),
	("clo", fn(a S) S { a clo }, fn(a Int) Int { a clo }),
	("cto", fn(a S) S { a cto }, fn(a Int) Int { a cto }),
	("popCount", fn(a S) S { a popCount }, fn(a Int) Int { a popCount }),
	("bitWidth", fn(a S) S { a bitWidth }, fn(a Int) Int { a bitWidth }),
	("bitCeil", fn(a S) S { a bitCeil }, fn(a Int) Int { a ceilRef }),
	("bitFloor", fn(a S) S { a bitFloor }, fn(a Int) Int { a bitFloor }),
	("hasSingleBit", fn(a S) S { a hasSingleBit }, fn(a Int) Int { a hasSingleBit ? 1 : 0 }),
];
let bits2 [I2] = [
	("rotl", fn(a S, b S) S { rotl(a, b) }, fn(a Int, b Int) Int { rotl(a, b) }, P),
	("rotr", fn(a S, b S) S { rotr(a, b) }, fn(a Int, b Int) Int { rotr(a, b) }, P),
	("ushr", fn(a S, b S) S { a >>> b }, fn(a Int, b Int) Int { a >>> b }, P),
];
-- i32: the same operator built from others
type W1 = (String, (S) S, (S) S);
let narrow [W1] = [
	("clo", fn(a S) S { a clo }, fn(a S) S { ~a clz }),
	("cto", fn(a S) S { a cto }, fn(a S) S { ~a ctz }),
	("bitFloor", fn(a S) S { a bitFloor }, fn(a S) S { select2(a == 0, 0, 1 asSignal i32 << (a bitWidth - 1)) }),
	("bitCeil", fn(a S) S { a bitCeil }, fn(a S) S { select2(a < 0, 0, select2(a < 2, 1, 1 asSignal i32 << ((a - 1) bitWidth))) }),
	("hasSingleBit", fn(a S) S { a hasSingleBit }, fn(a S) S { a popCount == 1 }),
	("rotl", fn(a S) S { a rotl(5) }, fn(a S) S { (a << 5) | (a >>> 27) }),
	("rotr", fn(a S) S { a rotr(5) }, fn(a S) S { (a >>> 5) | (a << 27) }),
];
let float1 [F1] = [
	("sign", fn(a S) S { a sign }, fn(a Float) Float { a sign toFloat }, X),
	("erf", fn(a S) S { a erf }, fn(a Float) Float { a erf }, X),
	("erfc", fn(a S) S { a erfc }, fn(a Float) Float { a erfc }, X),
	("lgamma", fn(a S) S { a lgamma }, fn(a Float) Float { a lgamma }, G),
	("tgamma", fn(a S) S { a tgamma }, fn(a Float) Float { a tgamma }, G),
];
let float2 [F2] = [
	("cmp", fn(a S, b S) S { cmp(a, b) }, fn(a Float, b Float) Float { cmp(a, b) toFloat }),
	("bend", fn(a S, b S) S { bend(a, b) }, fn(a Float, b Float) Float { bendRef(a, b) }),
];

var cases [(String, GraphFn)] = [];

-- 1 where r and the reference differ. Not `abs > tol`, which a NaN passes.
-- A constant is stored as a Float, so a 64-bit one is compared in halves.
fn offI(r S, want [Int]) S = (r != want asSignal) f32;
fn offBits(r S, want [Int]) S {
	var hi [Int] = [];
	var lo [Int] = [];
	for (w : want) { hi push!(w >>> 32); lo push!(w & 0xFFFFFFFF); }
	(r >>> 32 != hi asSignal) f32 + (r & 0xFFFFFFFF != lo asSignal) f32
}
fn offF(r S, want [Float], tol Float) S = 1.0 - (abs(r - want asSignal) <= tol) f32 |> f32;

for (n : [1, 5, 8]) {
	for (form : ["fold", "plain", "vec"]) {
		if (form == "vec" && n == 1) { continue; }
		let fold = form == "fold";
		fn emit(name String, g () S) Void {
			let work = fn() S { form == "vec" ? (zero64() f32 + firstF(X, n)) sin * 1e-30 : 0.0 asSignal };
			cases push!(("%^_%^_%^" fmt(name, form, n), fn() S { g() + work() |> outlet }));
		}
		fn li(xs [Int]) S = fold ? firstI(xs, n) asSignal i64 : firstI(xs, n) asSignal + zero64();
		fn lf(xs [Float]) S = fold ? firstF(xs, n) asSignal f64 : firstF(xs, n) asSignal + zero64() f64;
		fn refs1(f (Int) Int, xs [Int]) [Int] { var r [Int] = []; for (x : firstI(xs, n)) { r push!(f(x)); } r }
		fn refs2(f (Int, Int) Int, xs [Int], ys [Int]) [Int] { var r [Int] = []; var i = 0; while (i < n) { r push!(f(xs[i], ys[i])); i = i + 1; } r }
		for (c : int1 $ bits1) {
			let (name, op, rf) = c;
			emit("i64_" $ name, fn() S { offBits(op(li(A)), refs1(rf, A)) });
		}
		for (c : int2 $ bits2) {
			let (name, op, rf, ys) = c;
			emit("i64_" $ name, fn() S { offBits(op(li(A), li(ys)), refs2(rf, A, ys)) });
		}
		for (c : float1) {
			let (name, op, rf, xs) = c;
			let r = mapF(rf, firstF(xs, n));
			emit("f64_" $ name, fn() S { offF(op(lf(xs)), r, 1e-9) });
			if (!fold) { emit("f32_" $ name, fn() S { offF(op(lf(xs) f32), r, 1e-4) }); }
		}
		for (c : float2) {
			let (name, op, rf) = c;
			let r = mapF(rf, firstF(X, n), Y);
			emit("f64_" $ name, fn() S { offF(op(lf(X), lf(Y)), r, 1e-9) });
			if (!fold) { emit("f32_" $ name, fn() S { offF(op(lf(X) f32, lf(Y) f32), r, 1e-5) }); }
		}
		if (!fold) {
			for (c : int1) {
				let (name, op, rf) = c;
				emit("i32_" $ name, fn() S { offI(op(li(A) i32), refs1(rf, A)) });
			}
			for (c : int2) {
				let (name, op, rf, ys) = c;
				emit("i32_" $ name, fn() S { offI(op(li(A) i32, li(ys) i32), refs2(rf, A, ys)) });
			}
			for (c : narrow) {
				let (name, op, same) = c;
				emit("i32_" $ name, fn() S { (op(li(A) i32) != same(li(A) i32)) f32 });
			}
		}
	}
}

match (getEnv("OPS_SHARD")) {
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
