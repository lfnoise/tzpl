-- The operations along an axis over sizes that depend on instantiation
-- arguments (devplans/DYNAMIC_DIMS_DESIGN.md, step 6).
--
-- Each case applies one operation, along one axis, to input ports whose
-- shape is made of the arguments `a` and `b`: a row [a], a matrix [a, b],
-- and tensors [2, a, b] and [a, 3, b]. run_dim_bodies_test.sh builds every
-- case twice at each argument tuple, as the general body and with the
-- numbers written in, and requires the same samples (or a refusal on both
-- sides, as for drop(1) of an axis of length 1).
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;

fn A() Dim = arg("a", 3);
fn B() Dim = arg("b", 2);
fn ixSpec() ControlSpec = lspec(0.0, 8.0, 1.0);

var cases [(String, GraphFn)] = [];

-- The cases for one shape of rank r: `sh` makes the shape (inside the graph
-- function, where `arg` has a def to belong to).
fn axisCases(tag String, r Int, sh fn() Shape) Void {
	let x = fn() S { inlet(FLOAT32, sh(), "in") };
	let y = fn() S { inlet(FLOAT32, sh(), "other") };
	let ix = fn() S { control("ix", ixSpec()) i32 };
	var a0 = 0 - 1;
	while (a0 < r) {
		let a = a0;          -- a fresh binding per case (the builders run later)
		let t = "%^_ax%^" fmt(tag, a < 0 ? "m1" : a toString);
		cases push!(("take_" $ t, fn() S { x() take(2, a) outlet }));
		cases push!(("drop_" $ t, fn() S { x() drop(1, a) outlet }));
		cases push!(("stutter_" $ t, fn() S { x() stutter(2, a) outlet }));
		cases push!(("ncyc_" $ t, fn() S { x() ncyc(2, a) outlet }));
		cases push!(("slice_" $ t, fn() S { x() slice(1, 2, a) outlet }));
		cases push!(("reverse_" $ t, fn() S { x() reverse(a) outlet }));
		cases push!(("rotate_" $ t, fn() S { x() rotate(ix(), a) outlet }));
		cases push!(("slicev_" $ t, fn() S { x() slice(ix(), 2, a) outlet }));
		cases push!(("sum_" $ t, fn() S { x() sum(a) outlet }));
		cases push!(("scan_" $ t, fn() S { x() scan(BinaryOp.add, a) outlet }));
		cases push!(("join_" $ t, fn() S { [x(), y()] join(a) outlet }));
		cases push!(("at_" $ t, fn() S { x() at(ix(), a) outlet }));
		cases push!(("atvec_" $ t, fn() S { x() at(control("ixs", ixSpec(), 3) i32, a) outlet }));
		cases push!(("put_" $ t, fn() S { x() put(ix(), control("v", lspec(-1.0, 1.0, 0.5)), a) outlet }));
		a0 = a0 + 1;
	}
	var k0 = 0;
	while (k0 <= r && r < MAX_RANK) {
		let k = k0;
		cases push!(("stack_%^_%^" fmt(tag, k), fn() S { [x(), y()] stack(k) outlet }));
		k0 = k0 + 1;
	}
	cases push!(("sumall_" $ tag, fn() S { x() sum outlet }));
	cases push!(("flat_" $ tag, fn() S { x() reshape([-1]) tanh outlet }));
	-- views read by reductions and by other views, with no copy
	cases push!(("revsum_" $ tag, fn() S { (x() * 2.0) reverse(0) sum(-1) outlet }));
	cases push!(("stutsum_" $ tag, fn() S { x() stutter(2, 0) sum outlet }));
	cases push!(("revtake_" $ tag, fn() S { x() reverse(-1) take(2, -1) outlet }));
	if (r >= 2) { cases push!(("transpose_" $ tag, fn() S { x() transpose outlet })); }
}

axisCases("r1", 1, fn() Shape { row(A()) });
axisCases("r2", 2, fn() Shape { matrix(A(), B()) });
axisCases("r3", 3, fn() Shape { cuboid(2, A(), B()) });
axisCases("r3m", 3, fn() Shape { cuboid(A(), 3, B()) });
cases push!(("permute_r3", fn() S { inlet(FLOAT32, cuboid(2, A(), B()), "in") transpose([1, 2, 0]) outlet }));
cases push!(("pairs", fn() S { inlet(FLOAT32, A() * 2, "in") reshape([-1, 2]) sum(1) outlet }));
cases push!(("joinAB", fn() S { [inlet(FLOAT32, A(), "x"), inlet(FLOAT32, B(), "y"), control("g", ixSpec())] join outlet }));

-- stack broadcasts its inputs against each other: rows of different
-- arguments, a matrix against a row, a one-channel signal first
cases push!(("stackAB", fn() S { [inlet(FLOAT32, A(), "x"), inlet(FLOAT32, B(), "y")] stack outlet }));
cases push!(("stackMatRow", fn() S { [inlet(FLOAT32, matrix(A(), B()), "m"), inlet(FLOAT32, B(), "y")] stack(1) outlet }));
cases push!(("stackScalarFirst", fn() S { [control("g", ixSpec()), inlet(FLOAT32, A(), "x"), inlet(FLOAT32, A(), "y")] stack outlet }));

dumpCorpus(cases);
