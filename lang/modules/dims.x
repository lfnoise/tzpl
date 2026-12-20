-- Symbolic dimensions: sizes that are not known until a node is made.
--
-- A Dim is an integer that may depend on a def's instantiation arguments.
-- It is a polynomial in atoms with rational coefficients, kept in a canonical
-- form, so two Dims that print alike are the same size at every
-- instantiation. An atom is an argument (`arg`), or a size derived from
-- others that is not a polynomial in them: a least common multiple that
-- could not be reduced (`lcm(chans, 2)`, from broadcasting), or a quotient
-- rounded up (`ceilDiv(chans, 2)`, from `stride`).
--
--     let n = arg("chans", 2);
--     n * 2          -- twice as many
--     n // 2         -- half as many; records the condition "2 divides chans"
--     n - 1          -- records nothing: an argument is at least 1
--
-- Operations that are not valid for every value record a condition (DimCond).
-- The conditions of a def are checked when a node is made with its arguments.
--
-- A Dim made of numbers only is a number: every operation folds, and `value`
-- gives the Int. `value` of a symbolic Dim fails: code that needs the number
-- while the graph is built (to make n nodes) cannot take it from an argument.
--
-- RT-safe: pure arithmetic on small arrays; the argument and condition
-- lists are dynamic-scope state of the def being built.

---------------------------------------------------------------------------
-- Representation

-- coefficient num/den (den > 0, lowest terms) times the product of the atoms
-- (ids, ascending; an id repeats for a power).
struct DimTerm { num Int, den Int, atoms [Int] }

-- Terms in canonical order (fewer atoms first, then by atom ids), no two
-- with the same atoms, none with coefficient 0. No terms is 0.
struct Dim { terms [DimTerm] }

-- Atom ids: an argument's index, or DIM_DERIVED_BASE + the index of a
-- recorded derived size.
const DIM_DERIVED_BASE = 1000;

enum DimDerived {
	lcm([Dim]),          -- a set of sizes, in canonical order
	ceilDiv(Dim, Int),   -- a / k rounded up
}

struct DimArg { name String, init Int }

-- kinds of condition on the arguments
const DIM_DIVIDES = 0;       -- a divides b
const DIM_AT_LEAST = 1;      -- a >= b
const DIM_EQUAL = 2;         -- a == b
struct DimCond { kind Int, a Dim, b Dim }

-- The def being built: its arguments, the recorded derived sizes, its
-- conditions.
var `dimArgs [DimArg] = [];
var `dimDerived [DimDerived] = [];
var `dimConds [DimCond] = [];
-- Conditions that numbers broke while the def was built (a def with its
-- sizes written in): errors of the def, in words.
var `dimErrors [String] = [];

-- Building a def at given argument values. `dimArgValues` gives values by
-- argument order (an argument past its end keeps its default). With
-- `dimFixed` set, `arg` gives those numbers: the def is then an ordinary one
-- with the sizes written in (a body specialised for those values, or a
-- reference to compare the general body with). Without it they replace the
-- defaults of a def that keeps its arguments.
var `dimArgValues [Int] = [];
var `dimFixed Bool = false;
var `dimFixedNames [String] = [];

---------------------------------------------------------------------------
-- Construction

fn _gcdI(a Int, b Int) Int = b == 0 ? a abs : _gcdI(b, a % b);

fn asDim(n Int) Dim = n == 0 ? Dim { terms: [DimTerm]() } : Dim { terms: [DimTerm { num: n, den: 1, atoms: [Int]() }] };
fn asDim(d Dim) Dim = d;

fn _atomDim(id Int) Dim = Dim { terms: [DimTerm { num: 1, den: 1, atoms: [id] }] };

-- An instantiation argument of the def being built: an integer of at least
-- 1 given when a node is made, `init` when none is given. The same name is
-- the same argument.
fn arg(name String, init Int) Dim {
	if (`dimFixed) {
		var names [String] = `dimFixedNames;
		var k = 0;
		while (k < names length && names[k] != name) { k = k + 1; }
		if (k == names length) { names push!(name); }
		return (k < `dimArgValues length ? `dimArgValues[k] : init) asDim;
	}
	var args [DimArg] = `dimArgs;
	var i = 0;
	while (i < args length) {
		if (args[i].name == name) { return _atomDim(i); }
		i = i + 1;
	}
	if (init < 1) { panic("arg %^: the default must be at least 1 (got %^)" fmt(name, init)); }
	let k = args length;
	args push!(DimArg { name: name, init: k < `dimArgValues length ? `dimArgValues[k] : init });
	_atomDim(args length - 1)
}

---------------------------------------------------------------------------
-- Canonical form

fn _cmpAtoms(a [Int], b [Int]) Int {
	if (a length != b length) { return a length < b length ? -1 : 1; }
	var i = 0;
	while (i < a length) {
		if (a[i] != b[i]) { return a[i] < b[i] ? -1 : 1; }
		i = i + 1;
	}
	0
}

fn _mkTerm(num Int, den Int, atoms [Int]) DimTerm {
	let g = _gcdI(num, den);
	let s = den < 0 ? -1 : 1;
	DimTerm { num: s * num // g, den: s * den // g, atoms: atoms }
}

-- Sort the terms, add the ones with the same atoms, drop zeros.
fn _canon(ts [DimTerm]) Dim {
	var out [DimTerm] = [];
	for (t : ts) {
		if (t.num == 0) { continue; }
		var i = 0;
		var placed = false;
		while (i < out length && !placed) {
			let c = _cmpAtoms(t.atoms, out[i].atoms);
			if (c == 0) {
				out[i] = _mkTerm(out[i].num * t.den + t.num * out[i].den, out[i].den * t.den, t.atoms);
				placed = true;
			} else if (c < 0) {
				var grown [DimTerm] = [];
				var k = 0;
				while (k < i) { grown push!(out[k]); k = k + 1; }
				grown push!(_mkTerm(t.num, t.den, t.atoms));
				while (k < out length) { grown push!(out[k]); k = k + 1; }
				out = grown;
				placed = true;
			}
			i = i + 1;
		}
		if (!placed) { out push!(_mkTerm(t.num, t.den, t.atoms)); }
	}
	var kept [DimTerm] = [];
	for (t : out) { if (t.num != 0) { kept push!(t); } }
	Dim { terms: kept }
}

fn _sortedAtoms(a [Int], b [Int]) [Int] {
	var out [Int] = [];
	var i = 0;
	var j = 0;
	while (i < a length || j < b length) {
		if (j >= b length || (i < a length && a[i] <= b[j])) { out push!(a[i]); i = i + 1; }
		else { out push!(b[j]); j = j + 1; }
	}
	out
}

---------------------------------------------------------------------------
-- Queries

-- The same size at every instantiation.
fn ==(a Dim, b Dim) Bool {
	if (a.terms length != b.terms length) { return false; }
	var i = 0;
	while (i < a.terms length) {
		let x = a.terms[i];
		let y = b.terms[i];
		if (x.num != y.num || x.den != y.den || _cmpAtoms(x.atoms, y.atoms) != 0) { return false; }
		i = i + 1;
	}
	true
}
fn !=(a Dim, b Dim) Bool = !(a == b);
fn ==(a Dim, b Int) Bool = a == b asDim;
fn !=(a Dim, b Int) Bool = !(a == b asDim);

-- Whether d depends on no argument.
fn isNumber(d Dim) Bool = d.terms isEmpty || (d.terms length == 1 && d.terms[0].atoms isEmpty);
fn isSymbolic(d Dim) Bool = !(d isNumber);

-- The number, for a Dim that depends on no argument. A symbolic Dim has no
-- number while the graph is built: this is where a graph whose structure
-- would depend on an argument is refused.
fn value(d Dim) Int {
	if (d.terms isEmpty) { return 0; }
	if (d isSymbolic) {
		panic("the size %^ depends on an instantiation argument and has no value while the graph is built. A def whose number of nodes depends on an argument cannot take that argument when a node is made; build it for the sizes wanted." fmt(d toString));
	}
	let t = d.terms[0];
	if (t.den != 1) { panic("the size %^ is not a whole number" fmt(d toString)); }
	t.num
}
fn value(n Int) Int = n;

-- Whether every coefficient is a whole number.
fn _wholeCoeffs(d Dim) Bool {
	for (t : d.terms) { if (t.den != 1) { return false; } }
	true
}

-- The least value d can take, where that is known: every argument and
-- derived size is at least 1, so when no term but the constant is negative
-- the least value is at all atoms 1, the sum of the coefficients.
fn lowerBound(d Dim) Option<Int> {
	var num = 0;
	var den = 1;
	for (t : d.terms) {
		if (t.num < 0 && !(t.atoms isEmpty)) { return Option<Int>.none; }
		num = num * t.den + t.num * den;
		den = den * t.den;
	}
	-- round up: the value is a whole number
	let q = num // den;
	Option<Int>.some(q * den < num ? q + 1 : q)
}

fn _knownAtLeast(a Dim, b Dim) Bool = match ((a _sub(b)) lowerBound) {
	some(v): v >= 0;
	none: false;
};

-- Whether a is known to divide b: b / a is a polynomial with whole
-- coefficients, or the def has already been told so.
fn _knownDivides(a Dim, b Dim) Bool {
	if (a == 1) { return true; }
	match (_quotient(b, a)) {
		some(q): { if (q _wholeCoeffs) { return true; } }
		none: {}
	}
	for (c : `dimConds) {
		if (c.kind == DIM_DIVIDES && c.a == a && c.b == b) { return true; }
	}
	false
}

-- A condition that is not known to hold. On numbers it is decided now: a
-- broken one is an error of the def (what a def with arguments would refuse
-- when a node is made with those values).
fn _record(kind Int, a Dim, b Dim) Void {
	let c = DimCond { kind: kind, a: a, b: b };
	if (a isNumber && b isNumber) {
		if (!(c holds([Int]()))) {
			var errs [String] = `dimErrors;
			let m = "the sizes do not allow this: " $ c toString;
			if (!(errs contains(m))) { errs push!(m); }
		}
		return;
	}
	var conds [DimCond] = `dimConds;
	for (c : conds) { if (c.kind == kind && c.a == a && c.b == b) { return; } }
	conds push!(DimCond { kind: kind, a: a, b: b });
}

---------------------------------------------------------------------------
-- Arithmetic

fn _add(a Dim, b Dim) Dim = _canon(a.terms $ b.terms);
fn _neg(a Dim) Dim {
	var ts [DimTerm] = [];
	for (t : a.terms) { ts push!(DimTerm { num: -(t.num), den: t.den, atoms: t.atoms }); }
	Dim { terms: ts }
}
fn _sub(a Dim, b Dim) Dim = _add(a, b _neg);
fn _mul(a Dim, b Dim) Dim {
	var ts [DimTerm] = [];
	for (x : a.terms) {
		for (y : b.terms) { ts push!(_mkTerm(x.num * y.num, x.den * y.den, _sortedAtoms(x.atoms, y.atoms))); }
	}
	_canon(ts)
}

-- atoms `a` with atoms `b` taken out, or none if b is not among them
fn _atomsWithout(a [Int], b [Int]) Option<[Int]> {
	var out [Int] = [];
	var j = 0;
	for (x : a) {
		if (j < b length && b[j] == x) { j = j + 1; } else { out push!(x); }
	}
	j == b length ? Option<[Int]>.some(out) : Option<[Int]>.none
}

-- a / b as a polynomial (its coefficients may be fractions), where b is one
-- term or equals a; none otherwise.
fn _quotient(a Dim, b Dim) Option<Dim> {
	if (b.terms isEmpty) { return Option<Dim>.none; }
	if (a == b) { return Option<Dim>.some(1 asDim); }
	if (b.terms length != 1) { return Option<Dim>.none; }
	let d = b.terms[0];
	var ts [DimTerm] = [];
	for (t : a.terms) {
		match (_atomsWithout(t.atoms, d.atoms)) {
			some(rest): { ts push!(_mkTerm(t.num * d.den, t.den * d.num, rest)); }
			none: { return Option<Dim>.none; }
		}
	}
	Option<Dim>.some(_canon(ts))
}

fn +(a Dim, b Dim) Dim = _add(a, b);
fn +(a Dim, b Int) Dim = _add(a, b asDim);
fn +(a Int, b Dim) Dim = _add(a asDim, b);

-- A size is never negative: a - b records the condition a >= b unless that
-- is known.
fn -(a Dim, b Dim) Dim {
	if (!_knownAtLeast(a, b)) { _record(DIM_AT_LEAST, a, b); }
	_sub(a, b)
}
fn -(a Dim, b Int) Dim = a - b asDim;
fn -(a Int, b Dim) Dim = a asDim - b;

fn *(a Dim, b Dim) Dim = _mul(a, b);
fn *(a Dim, b Int) Dim = _mul(a, b asDim);
fn *(a Int, b Dim) Dim = _mul(a asDim, b);

-- Exact division: a // b records the condition that b divides a unless
-- that is known. The divisor is a number, one term, or a itself.
fn //(a Dim, b Dim) Dim {
	if (a isNumber && b isNumber && _wholeCoeffs(a) && _wholeCoeffs(b)) {
		let bv = b value;
		if (bv == 0) { panic("a size divided by 0"); }
		if (a value % bv != 0) { _record(DIM_DIVIDES, b, a); }
		return (a value // bv) asDim;
	}
	match (_quotient(a, b)) {
		some(q): {
			if (!_knownDivides(b, a)) { _record(DIM_DIVIDES, b, a); }
			q
		}
		none: panic("%^ // %^: the division of sizes is not exact" fmt(a toString, b toString));
	}
}
fn //(a Dim, b Int) Dim = a // b asDim;
fn //(a Int, b Dim) Dim = a asDim // b;

-- Whether sizes a and b are the same, for a rule that needs them to be.
-- Two numbers: whether they are equal. Otherwise equal sizes are, and for
-- sizes that cannot be shown equal the condition a == b is recorded and the
-- answer is yes: the def is then refused, when a node is made, at the
-- arguments where they differ.
fn requireEqual(a Dim, b Dim) Bool {
	if (a == b) { return true; }
	if (a isNumber && b isNumber) { return false; }
	_record(DIM_EQUAL, a, b);
	true
}

-- Tell the def that d is a multiple of k: the condition is recorded, and
-- later divisions and broadcasts of d by k know it.
fn multipleOf(d Dim, k Int) Dim {
	if (!_knownDivides(k asDim, d)) { _record(DIM_DIVIDES, k asDim, d); }
	d
}

fn _lcmI(a Int, b Int) Int = (a == 0 || b == 0) ? max(a, b) : a // _gcdI(a, b) * b;

-- An order on Dims, for the canonical order of an lcm's sizes.
fn _cmpDim(a Dim, b Dim) Int {
	if (a.terms length != b.terms length) { return a.terms length < b.terms length ? -1 : 1; }
	var i = 0;
	while (i < a.terms length) {
		let x = a.terms[i];
		let y = b.terms[i];
		let c = _cmpAtoms(x.atoms, y.atoms);
		if (c != 0) { return c; }
		if (x.num * y.den != y.num * x.den) { return x.num * y.den < y.num * x.den ? -1 : 1; }
		i = i + 1;
	}
	0
}

-- The sizes of d if it is exactly a recorded lcm, else d itself.
fn _lcmParts(d Dim) [Dim] {
	if (d.terms length == 1) {
		let t = d.terms[0];
		if (t.num == 1 && t.den == 1 && t.atoms length == 1 && t.atoms[0] >= DIM_DERIVED_BASE) {
			match (`dimDerived[t.atoms[0] - DIM_DERIVED_BASE]) {
				lcm(sizes): { return sizes; }
				_: {}
			}
		}
	}
	[d]
}

-- The least common multiple of two sizes: the size of one dimension when
-- sizes a and b broadcast (2 channels against 3 is 6, cycling each).
-- It reduces where it can: numbers, equal sizes, a size of 1, a size known
-- to divide another (`n` against `2 * n`; `2` against an `n` declared
-- `multipleOf(2)`). What is left is an atom, `lcm(chans, 2)`, an ordinary
-- size for further arithmetic. Nothing is refused and no condition is
-- recorded: a def with arguments broadcasts as the same def written with
-- the numbers would.
fn lcm(a Dim, b Dim) Dim {
	if (a == b) { return a; }
	-- 0 channels: a shape not yet known
	if (a.terms isEmpty) { return b; }
	if (b.terms isEmpty) { return a; }
	-- the sizes of both, nested lcms flattened, the numbers folded into one
	var k = 1;
	var parts [Dim] = [];
	for (x : _lcmParts(a) $ _lcmParts(b)) {
		if (x isNumber && _wholeCoeffs(x)) { k = _lcmI(k, x value); continue; }
		var seen = false;
		for (y : parts) { if (x == y) { seen = true; } }
		if (!seen) { parts push!(x); }
	}
	if (parts isEmpty) { return k asDim; }
	if (k != 1) { parts push!(k asDim); }
	-- drop a size known to divide another
	var kept [Dim] = [];
	var i = 0;
	while (i < parts length) {
		var absorbed = false;
		var j = 0;
		while (j < parts length) {
			if (j != i && _knownDivides(parts[i], parts[j])
			    && !(_knownDivides(parts[j], parts[i]) && j > i)) { absorbed = true; }
			j = j + 1;
		}
		if (!absorbed) { kept push!(parts[i]); }
		i = i + 1;
	}
	if (kept length == 1) { return kept[0]; }
	-- canonical order
	var sorted [Dim] = [];
	for (x : kept) {
		var at = 0;
		while (at < sorted length && _cmpDim(sorted[at], x) < 0) { at = at + 1; }
		var grown [Dim] = [];
		var q = 0;
		while (q < at) { grown push!(sorted[q]); q = q + 1; }
		grown push!(x);
		while (q < sorted length) { grown push!(sorted[q]); q = q + 1; }
		sorted = grown;
	}
	_derivedDim(DimDerived.lcm(sorted))
}

fn _sameDerived(a DimDerived, b DimDerived) Bool {
	match (a) {
		lcm(xs): match (b) {
			lcm(ys): {
				if (xs length != ys length) { return false; }
				var q = 0;
				while (q < xs length) { if (xs[q] != ys[q]) { return false; } q = q + 1; }
				true
			}
			_: false;
		};
		ceilDiv(x, k): match (b) { ceilDiv(y, j): k == j && x == y; _: false; };
	}
}

-- The atom of a derived size: one atom for equal ones.
fn _derivedDim(x DimDerived) Dim {
	var table [DimDerived] = `dimDerived;
	var id = 0;
	while (id < table length) {
		if (_sameDerived(table[id], x)) { return _atomDim(DIM_DERIVED_BASE + id); }
		id = id + 1;
	}
	table push!(x);
	_atomDim(DIM_DERIVED_BASE + table length - 1)
}

-- a / k rounded up: how many elements every k-th of a takes. The exact
-- quotient where k is known to divide a; otherwise an atom, and no
-- condition is recorded.
fn ceilDiv(a Dim, k Int) Dim {
	if (k < 1) { panic("a size divided by %^" fmt(k)); }
	if (a isNumber) { return ((a value + k - 1) // k) asDim; }
	if (_knownDivides(k asDim, a)) { return a // k; }
	_derivedDim(DimDerived.ceilDiv(a, k))
}
fn lcm(a Dim, b Int) Dim = lcm(a, b asDim);
fn lcm(a Int, b Dim) Dim = lcm(a asDim, b);
-- The size of one dimension when sizes a and b broadcast: their lcm.
fn broadcastDim(a Dim, b Dim) Dim = lcm(a, b);

---------------------------------------------------------------------------
-- Printing

fn _atomName(id Int) String {
	if (id >= DIM_DERIVED_BASE) {
		let k = id - DIM_DERIVED_BASE;
		if (k >= `dimDerived length) { return "size#%^" fmt(k); }
		return match (`dimDerived[k]) {
			lcm(sizes): {
				var parts [String] = [];
				for (x : sizes) { parts push!(x toString); }
				"lcm(%^)" fmt(parts join(", "))
			}
			ceilDiv(a, n): "ceil((%^)/%^)" fmt(a toString, n);
		};
	}
	let args = `dimArgs;
	id < args length ? args[id].name : "arg#%^" fmt(id)
}

fn _termString(t DimTerm) String {
	var parts [String] = [];
	let n = t.num abs;
	if (n != 1 || t.atoms isEmpty) { parts push!(n toString); }
	for (a : t.atoms) { parts push!(_atomName(a)); }
	let body = parts join("*");
	t.den == 1 ? body : "%^/%^" fmt(body, t.den)
}

-- "chans", "2*chans", "chans/2", "ins*outs + 1".
fn toString(d Dim) String {
	if (d.terms isEmpty) { return "0"; }
	-- highest degree first (the constant last), each degree in atom order
	var s = "";
	var deg = d.terms[d.terms length - 1].atoms length;
	while (deg >= 0) {
		for (t : d.terms) {
			if (t.atoms length != deg) { continue; }
			if (s length == 0) { s = (t.num < 0 ? "-" : "") $ _termString(t); }
			else { s = s $ (t.num < 0 ? " - " : " + ") $ _termString(t); }
		}
		deg = deg - 1;
	}
	s
}

-- "[2, chans]"
fn dimsString(ds [Dim]) String {
	var parts [String] = [];
	for (d : ds) { parts push!(d toString); }
	"[" $ parts join(", ") $ "]"
}

fn toString(c DimCond) String {
	if (c.kind == DIM_DIVIDES) { return "%^ divides %^" fmt(c.a toString, c.b toString); }
	if (c.kind == DIM_AT_LEAST) { return "%^ >= %^" fmt(c.a toString, c.b toString); }
	"%^ == %^" fmt(c.a toString, c.b toString)
}

---------------------------------------------------------------------------
-- Evaluation at given argument values (what a node's making does)

fn _atomValue(id Int, vals [Int]) Int {
	if (id >= DIM_DERIVED_BASE) {
		return match (`dimDerived[id - DIM_DERIVED_BASE]) {
			lcm(sizes): {
				var v = 1;
				for (x : sizes) { v = _lcmI(v, eval(x, vals)); }
				v
			}
			ceilDiv(a, k): (eval(a, vals) + k - 1) // k;
		};
	}
	vals[id]
}

-- The size at argument values `vals` (one per argument, in order).
fn eval(d Dim, vals [Int]) Int {
	var num = 0;
	var den = 1;
	for (t : d.terms) {
		var v = t.num;
		for (a : t.atoms) { v = v * _atomValue(a, vals); }
		num = num * t.den + v * den;
		den = den * t.den;
	}
	num // den
}

fn holds(c DimCond, vals [Int]) Bool {
	let a = eval(c.a, vals);
	let b = eval(c.b, vals);
	if (c.kind == DIM_DIVIDES) { return a != 0 && b % a == 0; }
	if (c.kind == DIM_AT_LEAST) { return a >= b; }
	a == b
}

-- The first condition of the def being built that `vals` breaks, as text;
-- none when they are all met.
fn brokenCondition(vals [Int]) Option<String> {
	var i = 0;
	for (v : vals) {
		if (v < 1) { return Option<String>.some("%^ >= 1" fmt(_atomName(i))); }
		i = i + 1;
	}
	for (c : `dimConds) {
		if (!(c holds(vals))) { return Option<String>.some(c toString); }
	}
	Option<String>.none
}
