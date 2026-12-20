-- `continue` and `break` in a branch of a loop body must not disturb what the
-- compiler knows about the registers: the code after the branch still runs
-- with every local of the body live. They used to drop the types of those
-- registers, so the stack maps that followed left the locals out until each
-- was next read, and a collection in between freed an object still in use.
-- The stack maps after each branch must root name, and x where it is live.

fn busy(n Int) Int {
	var i = 0;
	var sum = 0;
	while (i < n) { sum = sum + (i toString $ "!") length; i = i + 1; }
	sum
}

fn afterContinue(xs [String], skip Int) [String] {
	var out [String] = [];
	for (x : xs) {
		let name = x $ "-" $ x;
		if (x length == skip) { continue; }
		let n = busy(200);
		out push!(name $ n toString);
	}
	out
}

fn afterBreak(xs [String], stop Int) [String] {
	var out [String] = [];
	var i = 0;
	while (i < xs length) {
		let name = xs[i] $ "+" $ xs[i];
		if (name length == stop) { break; }
		let n = busy(200);
		out push!(name $ n toString);
		i = i + 1;
	}
	out
}

disassemble(afterContinue);
disassemble(afterBreak);

-- and with collections starting at many different places
let xs = ["a", "bb", "ccc", "dddd"];
var round = 0;
var bad = 0;
while (round < 400) {
	let a = afterContinue(xs, 2);
	let b = afterBreak(xs, 9);
	if (a join(" ") != "a-a690 ccc-ccc690 dddd-dddd690") { bad = bad + 1; }
	if (b join(" ") != "a+a690 bb+bb690 ccc+ccc690") { bad = bad + 1; }
	round = round + 1;
}
afterContinue(xs, 2) println;
afterBreak(xs, 9) println;
bad println;
