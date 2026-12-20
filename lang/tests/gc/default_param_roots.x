-- Parameters with default values and the collector's stack maps. The code
-- that stores a default used to give the parameter's register the type of the
-- default, so an object passed for a parameter whose default is a number was
-- left out of the stack maps until it was first read, and a collection before
-- that freed it. And while one default is evaluated, the parameters after it
-- hold nothing yet, so they must not be traced.

constraint Label = String | Int;
fn text(s String) String = s;
fn text(s Int) String = "n" $ s toString;

-- enough allocation for whole collection cycles
fn busy(n Int) Int {
	var i = 0;
	var sum = 0;
	while (i < n) { sum = sum + (i toString $ "!") length; i = i + 1; }
	sum
}

fn tagged(n Int, a Label = 5, b Label = 6) String {
	let k = busy(n);
	a text $ "/" $ b text $ "/" $ k toString
}

fn slow(s String) String { busy(3000); s $ "." }
fn chained(n Int, a String = slow("a"), b String = slow("b"), c String = slow("c")) String {
	busy(n);
	a $ b $ c
}

var bad = 0;
var round = 0;
while (round < 60) {
	let r = round toString;
	if (tagged(3000, "x" $ r, "y" $ r) != "x" $ r $ "/y" $ r $ "/13890") { bad = bad + 1; }
	if (tagged(3000, "x" $ r) != "x" $ r $ "/n6/13890") { bad = bad + 1; }
	if (chained(3000) != "a.b.c.") { bad = bad + 1; }
	if (chained(3000, "p" $ r) != "p" $ r $ "b.c.") { bad = bad + 1; }
	if (chained(3000, "p" $ r, "q" $ r, "s" $ r) != "p" $ r $ "q" $ r $ "s" $ r) { bad = bad + 1; }
	round = round + 1;
}
tagged(3000, "x", "y") println;
tagged(3000) println;
chained(3000) println;
bad println;
