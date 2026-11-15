-- Symbolic dimensions in the front end (devplans/DYNAMIC_DIMS_DESIGN.md,
-- step 1): `arg` gives a Dim, shapes hold Dims, the graph carries the def's
-- arguments and the conditions its sizes recorded. A def with arguments is
-- refused by synthc for now; a graph whose Dims are all numbers compiles as
-- it always did. Output is compared with dim_shapes_check.expected.

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;

fn show(name String, f GraphFn) Void {
	let g = makeGraph(f);
	println("== " $ name);
	var names [String] = [];
	for (a : g.dimArgs) { names push!("%^ = %^" fmt(a.name, a.init)); }
	println("args: " $ names join(", "));
	var `dimArgs [DimArg] = g.dimArgs;
	var `dimLcms [[Dim]] = g.dimLcms;
	var `dimConds [DimCond] = g.dimConds;
	for (e : g.exprs) {
		match (e.kind) {
			inlet(t, sh, nm, _): println("  inlet %^: %^" fmt(nm, sh toString));
			random(_, _, sh): println("  random: %^" fmt(sh toString));
			_: {}
		}
	}
	for (c : g.dimConds) { println("  cond: " $ c toString); }
	let cpp = compileToCpp(g, name);
	println(cpp startsWith("error:") ? cpp : "compiled, %^ lines" fmt((cpp split("\n")) length));
}

show("lpfN", fn() S {
	let n = arg("chans", 2);
	inlet(FLOAT32, n, "in") lpf(control("freq", espec(20.0, 20000.0, 440.0), n)) outlet
});
show("pairs", fn() S {
	let n = arg("chans", 2);
	inlet(FLOAT32, [n // 2, 2 asDim], "in") * control("gain", lspec(0.0, 1.0, 0.5), [n // 2, 1 asDim]) |> outlet
});
show("matrixMix", fn() S {
	let i = arg("ins", 2);
	let o = arg("outs", 2);
	inlet(FLOAT32, matrix(o, i), "m") * white(i) |> outlet
});
show("noiseN", fn() S { white(arg("chans", 2)) * 0.1 |> outlet });
-- broadcasting: the least common multiple, as for numbers
show("stereoPairs", fn() S {
	let n = arg("chans", 2);
	let sh = broadcast(row(n), row(2));
	let g = control("gain", lspec(0.0, 1.0, 0.5), sh);
	inlet(FLOAT32, n, "in") * g |> outlet
});
show("evenPairs", fn() S {
	let n = arg("chans", 2) multipleOf(2);
	inlet(FLOAT32, broadcast(row(n), row(2)), "in") outlet
});
show("either", fn() S {
	let a = arg("a", 2);
	let b = arg("b", 2);
	inlet(FLOAT32, broadcast(row(a), row(b)), "in") outlet
});
-- no arguments: numbers only
show("fixed", fn() S { white(3) * 0.1 |> outlet });
show("folded", fn() S { let n = 6 asDim; white(n // 2 + 1) * inlet(FLOAT32, matrix(n // 3, 2), "in") |> outlet });
