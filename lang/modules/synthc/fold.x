-- synthc/fold.x
-- Compile-time constant folding for unary/binary/compare/cast on constant
-- vectors, ported from synthdef_matrix.cpp (unary_op / binary_op / compare_op /
-- to_int / to_float). The C++ folds these at graph construction, so synthc must
-- fold identically for its analysis dump (and codegen) to match.
--
-- Storage mirrors the C++ Constant: ConstVal.ints (i64 vector) or
-- ConstVal.floats (f64 vector). The s-expression front-end the C++ consumes
-- always builds f64 storage, so importer.x imports every front-end constant as
-- floats; i64 storage only arises from a cast-to-int fold. Folding follows the
-- C++ std::visit rules: float ops promote int operands to float; integer ops
-- stay integer; compares always produce an i64 (-1 true / 0 false) result.

import synthdef.*;
import synthc.ir.*;

const PI = 3.141592653589793;

---------------------------------------------------------------------------
-- Cyclic element access. Operands of a binary fold are first expanded to
-- their broadcast shape (gatherShape), so this wrap only serves a scalar.

fn _atF(v ConstVal, i Int) Float = match (v) {
	ints(a):   a[i % a length] toFloat;
	floats(a): a[i % a length];
};

fn _atI(v ConstVal, i Int) Int = match (v) {
	ints(a):   a[i % a length];
	floats(a): a[i % a length] toInt;
};

-- v (of shape src) broadcast to shape out: element w is v's element at
-- broadcastChannel(src, out, w).
fn gatherShape(v ConstVal, src Shape, out Shape) ConstVal {
	if (src == out) { return v; }
	let n = out chans;
	match (v) {
		ints(a): {
			var r [Int] = [];
			var w = 0;
			while (w < n) { r push!(a[broadcastChannel(src, out, w) % a length]); w = w + 1; }
			ConstVal.ints(r)
		}
		floats(a): {
			var r [Float] = [];
			var w = 0;
			while (w < n) { r push!(a[broadcastChannel(src, out, w) % a length]); w = w + 1; }
			ConstVal.floats(r)
		}
	}
}

fn _isInts(v ConstVal) Bool = match (v) { ints(_): true; floats(_): false; };

fn _broadcastSize(a ConstVal, b ConstVal) Int = max(a constSize, b constSize);

---------------------------------------------------------------------------
-- Casts (to_int / to_float)

fn toFloatStorage(v ConstVal) ConstVal = match (v) {
	ints(a):   ConstVal.floats(a toFloat);
	floats(_): v;
};

fn toIntStorage(v ConstVal) ConstVal = match (v) {
	ints(_):   v;
	floats(a): ConstVal.ints(a map(fn(x Float) Int { x toInt }));
};

-- foldCast returns the folded ConstVal AND the cast's init_type (= target type),
-- matching cast_op which sets b->init_type = type.
fn foldCast(v ConstVal, op CastOp) ConstVal = match (op) {
	i32: v toIntStorage;
	i64: v toIntStorage;
	f32: v toFloatStorage;
	f64: v toFloatStorage;
};

---------------------------------------------------------------------------
-- Float modulo (floored), matching synthdef::mod.

fn _fmodFloored(x Float, y Float) Float {
	let r = x - y * (x / y) floor;
	r
}

fn _imodFloored(x Int, y Int) Int {
	let r = x % y;
	r < 0 ? r + y : r
}

---------------------------------------------------------------------------
-- Unary

-- The helpers of tzpl_matrix_transform.hpp, for constants.
fn _idiv(x Int, y Int) Int = y == 0 ? 0 : x // y;
fn _bendI(x Int, y Int) Int = y == 0 ? 0 : y - (y - _imodFloored(x, 2 * y)) abs;
fn _bendF(x Float, y Float) Float = y - (y - _fmodFloored(x, 2.0 * y)) abs;
-- 0 where the power of two does not fit
fn _bitCeil(x Int) Int = x < 0 && x != 1 << 63 ? 0 : x bitCeil;

fn _applyFloatUnary(op UnaryOp, x Float) Float = match (op) {
	neg: 0.0 - x;  abs: x abs;  sign: x sign toFloat;
	floor: x floor;  ceil: x ceil;  trunc: x trunc;  round: x round;
	sqrt: x sqrt;  cbrt: x cbrt;
	log: x log;  log2: x log2;  log10: x log10;  log1p: x log1p;
	exp: x exp;  exp2: x exp2;  exp10: x exp10;  expm1: x expm1;
	sin: x sin;  cos: x cos;  tan: x tan;
	asin: x asin;  acos: x acos;  atan: x atan;
	sinh: x sinh;  cosh: x cosh;  tanh: x tanh;
	asinh: x asinh;  acosh: x acosh;  atanh: x atanh;
	sinpi: (PI * x) sin;  cospi: (PI * x) cos;  tanpi: (PI * x) tan;
	erf: x erf;  erfc: x erfc;  lgamma: x lgamma;  tgamma: x tgamma;
	_: x;            -- unreachable for supported ops
};

fn _applyIntUnary(op UnaryOp, x Int) Int = match (op) {
	neg: 0 - x;  abs: x abs;  sign: x sign;  not: x == 0 ? 1 : 0;  bitNot: ~x;
	clz: x clz;  ctz: x ctz;  clo: x clo;  cto: x cto;
	bitCeil: x _bitCeil;  bitFloor: x bitFloor;  hasSingleBit: x hasSingleBit ? 1 : 0;
	popCount: x popCount;  bitWidth: x bitWidth;
	_: x;
};

-- Integer-only unary ops (ctz, clz, popCount, bitWidth, ...) have no float
-- interpretation; folding one over float storage would silently produce
-- garbage, so the importer must decline and leave the node unfolded (the
-- reference compiler emits the unfolded op, which then fails to compile --
-- refusing loudly beats folding wrong).
-- An op whose value depends on the width of the type folds only for i64,
-- the width the interpreter computes at: elsewhere the plugin computes it.
fn _needsWidth(op UnaryOp) Bool = op isIntUnop && op != UnaryOp.not && op != UnaryOp.bitNot;
fn _needsWidth(op BinaryOp) Bool = op == BinaryOp.rotl || op == BinaryOp.rotr || op == BinaryOp.unsignedShiftRight;

fn canFoldUnary(v ConstVal, t NumType, op UnaryOp) Bool =
	!(op isIntUnop) || (v _isInts && (!(op _needsWidth) || t == INT64));

-- Returns the folded ConstVal. Float unary ops promote int storage to float.
fn foldUnary(v ConstVal, op UnaryOp) ConstVal {
	let n = v constSize;
	if (op isFloatUnop || !(v _isInts)) {
		var out [Float] = [];
		var i = 0;
		while (i < n) { out push!(_applyFloatUnary(op, _atF(v, i))); i = i + 1; }
		ConstVal.floats(out)
	} else {
		var out [Int] = [];
		var i = 0;
		while (i < n) { out push!(_applyIntUnary(op, _atI(v, i))); i = i + 1; }
		ConstVal.ints(out)
	}
}

---------------------------------------------------------------------------
-- Binary

fn _applyFloatBinary(op BinaryOp, x Float, y Float) Float = match (op) {
	add: x + y;  sub: x - y;  mul: x * y;  div: x / y;
	mod: _fmodFloored(x, y);  bend: _bendF(x, y);  cmp: cmp(x, y) toFloat;
	min: min(x, y);  max: max(x, y);
	pow: pow(x, y);  hypot: hypot(x, y);  atan2: atan2(x, y);  copysign: copysign(x, y);
	_: x;
};

fn _applyIntBinary(op BinaryOp, x Int, y Int) Int = match (op) {
	add: x + y;  sub: x - y;  mul: x * y;  div: x // y;
	mod: _imodFloored(x, y);  bend: _bendI(x, y);  cmp: cmp(x, y);
	idiv: _idiv(x, y);  gcd: gcd(x, y);  lcm: lcm(x, y);  rotl: rotl(x, y);  rotr: rotr(x, y);
	bitAnd: x & y;  bitOr: x | y;  bitXor: x ^ y;
	shiftLeft: x << y;  shiftRight: x >> y;  unsignedShiftRight: x >>> y;
	min: min(x, y);  max: max(x, y);
	_: x;
};

-- As canFoldUnary, for the integer-only binary ops.
fn canFoldBinary(a ConstVal, b ConstVal, t NumType, op BinaryOp) Bool =
	!(op isIntBinop) || (a _isInts && b _isInts && (!(op _needsWidth) || t == INT64));

fn foldBinary(a ConstVal, b ConstVal, op BinaryOp) ConstVal {
	let n = _broadcastSize(a, b);
	let useFloat = op isFloatBinop || !(a _isInts) || !(b _isInts);
	if (useFloat) {
		var out [Float] = [];
		var i = 0;
		while (i < n) { out push!(_applyFloatBinary(op, _atF(a, i), _atF(b, i))); i = i + 1; }
		ConstVal.floats(out)
	} else {
		var out [Int] = [];
		var i = 0;
		while (i < n) { out push!(_applyIntBinary(op, _atI(a, i), _atI(b, i))); i = i + 1; }
		ConstVal.ints(out)
	}
}

---------------------------------------------------------------------------
-- Reduce a constant vector over `cols` columns (port of reduce_int/reduce_float
-- in synthdef_matrix.cpp). Input is reshaped as rows x cols; each output column
-- j is acc = a[j], then op-folded down the rows: acc = op(acc, a[row*cols + j]).

fn _reduceInts(a [Int], cols Int, op BinaryOp) [Int] {
	let rows = a length // cols;
	var out [Int] = [];
	var j = 0;
	while (j < cols) {
		var acc = a[j];
		var row = 1;
		while (row < rows) { acc = _applyIntBinary(op, acc, a[row * cols + j]); row = row + 1; }
		out push!(acc);
		j = j + 1;
	}
	out
}

fn _reduceFloats(a [Float], cols Int, op BinaryOp) [Float] {
	let rows = a length // cols;
	var out [Float] = [];
	var j = 0;
	while (j < cols) {
		var acc = a[j];
		var row = 1;
		while (row < rows) { acc = _applyFloatBinary(op, acc, a[row * cols + j]); row = row + 1; }
		out push!(acc);
		j = j + 1;
	}
	out
}

fn foldReduce(v ConstVal, cols Int, op BinaryOp) ConstVal = match (v) {
	ints(a):   ConstVal.ints(_reduceInts(a, cols, op));
	floats(a): ConstVal.floats(_reduceFloats(a, cols, op));
};

---------------------------------------------------------------------------
-- Compare (result is always an i64 vector: 1 true, 0 false, as the plugin computes)

fn _cmpF(op CompareOp, x Float, y Float) Int = match (op) {
	lt: x < y ? 1 : 0;  le: x <= y ? 1 : 0;
	eq: x == y ? 1 : 0;  ne: x != y ? 1 : 0;
	ge: x >= y ? 1 : 0;  gt: x > y ? 1 : 0;
};

fn _cmpI(op CompareOp, x Int, y Int) Int = match (op) {
	lt: x < y ? 1 : 0;  le: x <= y ? 1 : 0;
	eq: x == y ? 1 : 0;  ne: x != y ? 1 : 0;
	ge: x >= y ? 1 : 0;  gt: x > y ? 1 : 0;
};

fn foldCompare(a ConstVal, b ConstVal, op CompareOp) ConstVal {
	let n = _broadcastSize(a, b);
	let bothInt = a _isInts && b _isInts;
	var out [Int] = [];
	var i = 0;
	while (i < n) {
		if (bothInt) { out push!(_cmpI(op, _atI(a, i), _atI(b, i))); }
		else { out push!(_cmpF(op, _atF(a, i), _atF(b, i))); }
		i = i + 1;
	}
	ConstVal.ints(out)
}
