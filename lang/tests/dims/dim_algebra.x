-- The Dim algebra (lang/modules/dims.x): canonical form, folding of
-- numbers, the conditions operations record, and evaluation.
import dims.*;

fn show(label String, d Dim) Void { println(label $ " = " $ d toString); }
fn conds() Void {
	for (c : `dimConds) { println("  cond: " $ c toString); }
}
fn check(vals [Int]) String = match (brokenCondition(vals)) { some(m): "refused: " $ m; none: "accepted"; };

fn algebra() Void {
	var `dimArgs [DimArg] = [];
	var `dimDerived [DimDerived] = [];
	var `dimConds [DimCond] = [];
	let n = arg("chans", 2);
	let m = arg("outs", 3);
	show("n", n);
	show("n + n", n + n);
	show("n * 2", n * 2);
	show("2 * n + 1", 2 * n + 1);
	show("n * m", n * m);
	show("m * n", m * n);
	show("(n + 1) * (n - 1)", (n + 1) * (n - 1));
	show("n * 2 // 2", n * 2 // 2);
	show("n // 2", n // 2);
	show("n // 2 * 2", n // 2 * 2);
	show("n * m // n", n * m // n);
	show("n - m", n - m);
	show("n + m - m", n + m - m);
	println("n * m == m * n: " $ (n * m == m * n) toString);
	println("n + 1 == n: " $ (n + 1 == n) toString);
	println("n * 2 // 2 == n: " $ (n * 2 // 2 == n) toString);
	println("same arg again: " $ (arg("chans", 2) == n) toString);
	println("symbolic: " $ (n isSymbolic) toString $ " " $ ((n - n + 4) isSymbolic) toString);
	println("value of n - n + 4: " $ ((n - n + 4) value) toString);
	conds();
	println("eval n*m+1 at [5, 7]: " $ eval(n * m + 1, [5, 7]) toString);
	println("eval n//2 at [6, 1]: " $ eval(n // 2, [6, 1]) toString);
	println("[6, 2]: " $ check([6, 2]));
	println("[5, 2]: " $ check([5, 2]));
	println("[2, 6]: " $ check([2, 6]));
	println("[0, 1]: " $ check([0, 1]));
}

fn numbers() Void {
	var `dimArgs [DimArg] = [];
	var `dimDerived [DimDerived] = [];
	var `dimConds [DimCond] = [];
	let a = 6 asDim;
	let b = 4 asDim;
	show("6 + 4", a + b);
	show("6 - 4", a - b);
	show("6 * 4", a * b);
	show("6 // 4", a // b);
	show("6 - 6", a - a);
	println("value: " $ ((a * b + 1) value) toString);
	println("6 == 6: " $ (a == 6) toString $ ", 6 != 4: " $ (a != b) toString);
	show("broadcast 2, 3", broadcastDim(2 asDim, 3 asDim));
	show("broadcast 4, 6", broadcastDim(4 asDim, 6 asDim));
	show("broadcast 1, 5", broadcastDim(1 asDim, 5 asDim));
	println("conditions: " $ `dimConds length toString);
	-- numbers that break a condition: an error of the def, decided at once
	var `dimErrors [String] = [];
	show("4 - 6", b - a);
	show("6 multipleOf(4)", a multipleOf(4));
	show("6 multipleOf(3)", a multipleOf(3));
	for (e : `dimErrors) { println("  error: " $ e); }
}

fn broadcasting() Void {
	var `dimArgs [DimArg] = [];
	var `dimDerived [DimDerived] = [];
	var `dimConds [DimCond] = [];
	let n = arg("n", 2);
	let m = arg("m", 2);
	show("n, n", lcm(n, n));
	show("n, 1", lcm(n, 1));
	show("n, 2n", lcm(n, n * 2));
	show("2n, n", lcm(n * 2, n));
	show("n*m, n", lcm(n * m, n));
	show("2n, 2", lcm(n * 2, 2));
	show("n, 2", lcm(n, 2));
	show("2, n", lcm(2, n));
	show("n, m", lcm(n, m));
	show("m, n", lcm(m, n));
	show("lcm(n, m), m", lcm(lcm(n, m), m));
	show("lcm(n, 2), 3", lcm(lcm(n, 2), 3));
	show("lcm(n, 2), 4", lcm(lcm(n, 2), 4));
	show("lcm(n, 2), lcm(m, 3)", lcm(lcm(n, 2), lcm(m, 3)));
	show("lcm(n, 2), 2n", lcm(lcm(n, 2), n * 2));
	show("lcm(n, m) * 2 + 1", lcm(n, m) * 2 + 1);
	println("lcm(n, 2) == lcm(2, n): " $ (lcm(n, 2) == lcm(2, n)) toString);
	println("lcm(n, 2) == n: " $ (lcm(n, 2) == n) toString);
	println("conditions: " $ `dimConds length toString);
	println("eval lcm(n, 2) at n = 1, 2, 3, 6: %^ %^ %^ %^" fmt(eval(lcm(n, 2), [1, 1]), eval(lcm(n, 2), [2, 1]), eval(lcm(n, 2), [3, 1]), eval(lcm(n, 2), [6, 1])));
	println("eval lcm(n, m) at [4, 6]: " $ eval(lcm(n, m), [4, 6]) toString);
	println("[3, 5]: " $ check([3, 5]));
}

fn declared() Void {
	var `dimArgs [DimArg] = [];
	var `dimDerived [DimDerived] = [];
	var `dimConds [DimCond] = [];
	let n = arg("n", 2) multipleOf(2);
	show("n // 2", n // 2);
	show("n, 2", lcm(n, 2));
	show("n, 4", lcm(n, 4));
	let m = arg("m", 2);
	show("m, 2 before m // 2", lcm(m, 2));
	show("m // 2", m // 2);
	show("m, 2 after", lcm(m, 2));
	println("conditions: " $ `dimConds length toString);
	conds();
	println("[3, 2]: " $ check([3, 2]));
	println("[4, 2]: " $ check([4, 2]));
}

-- a / k rounded up: an atom, unless k is known to divide a
fn roundedUp() Void {
	var `dimArgs [DimArg] = [];
	var `dimDerived [DimDerived] = [];
	var `dimConds [DimCond] = [];
	let n = arg("n", 2);
	show("ceilDiv(7, 2)", ceilDiv(7 asDim, 2));
	show("ceilDiv(n, 2)", ceilDiv(n, 2));
	show("ceilDiv(2n, 2)", ceilDiv(n * 2, 2));
	show("ceilDiv(n + 1, 2) * 2", ceilDiv(n + 1, 2) * 2);
	show("ceilDiv(n, 2), 3", lcm(ceilDiv(n, 2), 3));
	println("the same: %^, not the same: %^" fmt(ceilDiv(n, 2) == ceilDiv(n, 2), ceilDiv(n, 2) == ceilDiv(n, 3)));
	println("eval at n = 1, 2, 3, 4: %^ %^ %^ %^" fmt(eval(ceilDiv(n, 2), [1]), eval(ceilDiv(n, 2), [2]), eval(ceilDiv(n, 2), [3]), eval(ceilDiv(n, 2), [4])));
	println("conditions: " $ `dimConds length toString);
}

roundedUp();
algebra();
numbers();
broadcasting();
declared();
