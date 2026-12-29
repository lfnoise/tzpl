-- graphdef.x
-- Graph defs: a graph of nodes, defined ahead of time from defs that are
-- already registered, and played as ONE node.
--
-- A graph def needs no compiler: it patches existing plugins together (the
-- engine's subgraph nodes, engine/src/tzpl_subgraph.hpp), where defSynth
-- compiles a new one. The patch is fixed once defined: the engine works out
-- its run order at definition, and newNode / play then instantiate the whole
-- graph at once. To the rest of the system the result is an ordinary def.
--
--     import graphdef.*;
--
--     defGraph("tremolo", fn() Void {
--         let lfo = ugen("sinosc", [control("rate", 0.1, 20.0, 4.0), g(0.5)]);
--         ugen("*", [inlet("in"), lfo]) outlet;
--     });
--     -- then, like any def:  newNode("tremolo", 100); connect(...);
--
-- Inside the build function:
--
--   ugen(def, args)        add a node of def `def`, feed its inputs in port
--                          order from `args`, and return its first output.
--                          Inputs past the end of `args` keep their spec's
--                          init value.
--   ugen(def, named)       the same, inputs by port name: ["freq": x].
--   ugenOuts(def, args)    as ugen, returning every output.
--   g(1.5), g([1.0, 2.0])  a constant to feed an input with.
--   inlet(name)            an input of the graph def. Its shape and spec are
--                          those of the inner input it feeds that the others
--                          broadcast from (the narrowest).
--   inlet(name, width)     the same, said to be `width` channels wide (for
--                          graphugens, which makes nodes as wide as what
--                          feeds them; see width below).
--   control(name, lo, hi, init)      an inlet with its own (linear) spec;
--   controlExp(name, lo, hi, init)   exponential. Both take a width too.
--   outlet(x), outlet(x, name)       an output of the graph def.
--
-- Sizes. A def may take instantiation arguments (a channel count, a voice
-- count: audio_engine's defArgs). Give an inner node its sizes with the *N
-- forms. A size is a Dim (dims.x), as in a synthdef: a constant, dim(4); an
-- argument of the graph def itself, arg("chans", 2), which
-- newNode("name", id, [8]) then sets per node; or arithmetic on them
-- (n * 2, n // 2, lcm(n, m)):
--
--     defGraph("trem", fn() Void {
--         let n = arg("chans", 2);
--         ugenN("gainN", [n], [inlet("in"), lfo]) outlet;
--         ugenN("pairSum", [n * 2], [inlet("wide")]) outlet;
--     });
--
--   arg(name, init)               an argument of the graph def (default init)
--   dim(4)                        a constant size
--   nodeN(def, sizes)             as node, made with those sizes
--   ugenN(def, sizes, args)       as ugen;  ugenOutsN likewise
--
-- A node made without sizes has its def's defaults. Sizes change shapes,
-- not the patch. Shapes are checked at the defaults when the graph is
-- defined, and again for each node made (newNode fails if they no longer
-- fit). A size that does not come to a whole number of at least 1 for a
-- node's arguments (n // 2 at 3) refuses the node.
--
-- An input takes ONE source; sum with an explicit node, as in a synthdef.
-- For a loop, make the node first and feed it afterwards:
--
--     let sum = node("+");
--     sum input(0, inlet("in")) input(1, sum out);     -- y = in + y[n-1]
--     sum out outlet;
--
-- Widths. Every G has a width, its channel count (`x width`, a Dim): a
-- constant's number of values, an inlet's or control's declared width (1
-- unless given), a node output's at the node's sizes. A node made with a
-- size that is an argument of the graph def has its output widths from its
-- def at 1, 2 and 3, which must be linear in the size (a library def's
-- are). graphugens uses them; ugen and node do not.
--
-- Buffers and sample banks. A graph def has its own, numbered from 0 in
-- the order made, as a synthdef's are: load, resize or replace buffer k of
-- a node of the graph def (loadBuffer(id, k, path) and the rest) and it
-- goes into each inner buffer bound to it, so several nodes can read one
-- table:
--
--     defGraph("pad", fn() Void {
--         let wave = buffer("wave");
--         let a = node("u_osc") bind(wave) input(0, g(220.0));
--         let b = node("u_osc") bind(wave) input(0, g(331.0));
--         ugen("u_add", [a out, b out]) outlet;
--     });
--
--   buffer(name), sampleBank(name)    a buffer / bank of the graph def
--   n bind(b), x bind(b)              bind the node's buffer (bank) 0 to b
--                                     (x: a node's output, for its node)
--   n bind(k, b)                      the node's buffer (bank) k
--
-- An inner buffer bound to none is unreachable.
--
-- For the ugens under their usual names (sinosc, rlpf, comb, + and * on G),
-- import graphugens, which exports this module.
--
-- A graph def nests one level: `def` cannot itself be a graph def.

import audio_engine.*;
import dims.*;
export dims.*;

-- Something an input can be fed with: a node's output, a constant, or an
-- inlet of the graph def.
struct G {
    kind Int,        -- 0 node output, 1 constant, 2 inlet
    a Int,           -- node (kind 0) or inlet (kind 2) index
    b Int,           -- output port (kind 0)
    vals [Float],    -- kind 1
    width Dim,       -- its number of channels (graphugens sizes nodes by it)
}

-- The number of channels of x: a constant's values, an inlet's declared
-- width (1 unless given), a node output's at the node's sizes.
fn width(x G) Dim = x.width;

-- A size for an inner node: a Dim (a constant, an argument of the graph
-- def, or arithmetic on them).
type GSize = Dim;

-- A node of the graph being built.
struct GNode {
    idx Int,
    def String,
}

-- A buffer, and a sample bank, of the graph def being built.
struct GBuffer { id Int }
struct GBank { id Int }

var _building = false;
var _nodes = [String]();
var _links = [Int]();
var _valueAddrs = [Int]();
var _valueData = [Float]();
var _inletNames = [String]();
var _inletDsts = [Int]();
var _inletSpecs = [Float]();
var _outletNames = [String]();
var _outlets = [Int]();
var _errors = [String]();
var _nodeArgs = [Int]();
var _outWidths = [[Dim]]();   -- per node, the width of each output
var _bufNames = [String]();
var _bufBinds = [Int]();       -- buffer, node, the node's buffer ID each
var _bankNames = [String]();
var _bankBinds = [Int]();      -- bank, node, the node's bank ID each

fn _reset() Void {
    _nodes clear!;
    _links clear!;
    _valueAddrs clear!;
    _valueData clear!;
    _inletNames clear!;
    _inletDsts clear!;
    _inletSpecs clear!;
    _outletNames clear!;
    _outlets clear!;
    _errors clear!;
    _nodeArgs clear!;
    _outWidths clear!;
    _bufNames clear!;
    _bufBinds clear!;
    _bankNames clear!;
    _bankBinds clear!;
}

fn _err(msg String) Void { _errors push!(msg); }

fn _check() Void {
    if (!_building) { _err("used outside defGraph"); }
}

-- A constant.
fn g(x Float) G = G { 1, 0, 0, [x], 1 asDim };
fn g(x Int) G = G { 1, 0, 0, [x toFloat], 1 asDim };
fn g(xs [Float]) G = G { 1, 0, 0, xs, xs length asDim };

fn _addInlet(name String, hasSpec Bool, lo Float, hi Float, init Float, warp Int, width Dim) G {
    _check();
    if (_inletNames contains(name)) { _err("inlet '" $ name $ "' declared twice"); }
    _inletNames push!(name);
    _inletSpecs append!([hasSpec ? 1.0 : 0.0, lo, hi, init, warp toFloat]);
    G { 2, _inletNames length - 1, 0, [Float](), width }
}

-- The width only says how wide the nodes it feeds through graphugens are
-- made; the inlet itself takes the shape of the narrowest inner input it
-- feeds (the one the others broadcast from).
fn inlet(name String) G = _addInlet(name, false, 0.0, 0.0, 0.0, 0, 1 asDim);
fn inlet(name String, width Dim) G = _addInlet(name, false, 0.0, 0.0, 0.0, 0, width);
fn inlet(name String, width Int) G = _addInlet(name, false, 0.0, 0.0, 0.0, 0, width asDim);
fn control(name String, lo Float, hi Float, init Float) G = _addInlet(name, true, lo, hi, init, 1, 1 asDim);
fn control(name String, lo Float, hi Float, init Float, width Dim) G = _addInlet(name, true, lo, hi, init, 1, width);
fn control(name String, lo Float, hi Float, init Float, width Int) G = _addInlet(name, true, lo, hi, init, 1, width asDim);
fn controlExp(name String, lo Float, hi Float, init Float) G = _addInlet(name, true, lo, hi, init, 2, 1 asDim);
fn controlExp(name String, lo Float, hi Float, init Float, width Dim) G = _addInlet(name, true, lo, hi, init, 2, width);
fn controlExp(name String, lo Float, hi Float, init Float, width Int) G = _addInlet(name, true, lo, hi, init, 2, width asDim);

-- `arg(name, init)`, an argument of the graph def, is dims.x's: a size,
-- `init` when newNode gives none; the same name is the same argument.

-- A constant size.
fn dim(n Int) Dim = n asDim;

-- A size as the engine takes it: an expression in postfix order, (op, value)
-- pairs (GraphDefDesc::ArgOp: 0 constant, 1 argument by index, 2 add,
-- 3 multiply, 4 divide, 5 lcm, 6 divide rounding up).
fn _sizeProg(d Dim, out [Int]) Void {
    if (d.terms isEmpty) { out append!([0, 0]); return; }
    let den = d commonDenom;
    var k = 0;
    for (t : d.terms) {
        out append!([0, numer(t.c) * (den // denom(t.c))]);
        for (at : t.atoms) {
            if (at >= DIM_DERIVED_BASE) {
                match (`dimDerived[at - DIM_DERIVED_BASE]) {
                    lcm(sizes): {
                        var first = true;
                        for (x : sizes) {
                            _sizeProg(x, out);
                            if (!first) { out append!([5, 0]); }
                            first = false;
                        }
                    }
                    ceilDiv(a, n): { _sizeProg(a, out); out append!([0, n, 6, 0]); }
                }
            } else {
                out append!([1, at]);
            }
            out append!([3, 0]);
        }
        if (k > 0) { out append!([2, 0]); }
        k = k + 1;
    }
    if (den != 1) { out append!([0, den, 4, 0]); }
}

-- Add a node of def `def`, made with `sizes` (its def's instantiation
-- arguments, in order; ones not given take their defaults).
fn nodeN(def String, sizes [GSize]) GNode {
    let n = node(def);
    if (hasSynthDef(def) && sizes length > defArgNames(def) length) {
        _err("'" $ def $ "' takes " $ (defArgNames(def) length toString) $ " sizes, not " $ (sizes length toString));
    }
    if (hasSynthDef(def)) { _outWidths[n.idx] = _sizedOutWidths(def, sizes); }
    if (!(sizes isEmpty)) {
        _nodeArgs append!([n.idx, sizes length]);
        for (z : sizes) {
            var prog [Int] = [];
            _sizeProg(z, prog);
            _nodeArgs append!([prog length // 2]);
            _nodeArgs append!(prog);
        }
    }
    n
}

-- The channel count of each output of `def` made with `args`.
fn _outCounts(def String, args [Int]) [Int] {
    var cs [Int] = [];
    for (p : defOutputs(def, args)) { cs push!(p.shape isEmpty ? 1 : p.shape product); }
    cs
}

-- The width of each output of a node of `def` made with `sizes`. With a
-- size that is an argument of the graph def, the def is asked at the
-- first sizes it was built for (two or three of them) and the width must
-- be linear in it (as a library def's is: chans, or
-- 2 x chans for a stereo effect).
fn _sizedOutWidths(def String, sizes [GSize]) [Dim] {
    var out [Dim] = [];
    var known = true;
    for (z : sizes) { if (z isSymbolic) { known = false; } }
    if (known) {
        var ints [Int] = [];
        for (z : sizes) { ints push!(z value); }
        for (c : _outCounts(def, ints)) { out push!(c asDim); }
        return out;
    }
    if (sizes length != 1) {
        _err("'" $ def $ "' made with more than one size that is an argument: its output widths are not known");
        for (c : _outCounts(def, [Int]())) { out push!(c asDim); }
        return out;
    }
    -- Probe the sizes the def was built for (a def need not have 1, 2, 3).
    var at [Int] = [];
    var counts [[Int]] = [];
    var s = 1;
    while (s <= 64 && at length < 3) {
        let c = _outCounts(def, [s]);
        if (!(c isEmpty)) { at push!(s); counts push!(c); }
        s = s + 1;
    }
    if (at length < 2) {
        _err("'" $ def $ "' is built for fewer than two sizes up to 64: the width of its outputs in a size that is an argument is not known");
        for (c : _outCounts(def, [Int]())) { out push!(c asDim); }
        return out;
    }
    let c1 = counts[0];
    var k = 0;
    while (k < c1 length) {
        let a = (counts[1][k] - c1[k]) // (at[1] - at[0]);
        let b = c1[k] - a * at[0];
        var j = 0;
        while (j < at length) {
            if (counts[j][k] != a * at[j] + b) {
                _err("the width of output " $ (k toString) $ " of '" $ def $ "' is not linear in its size");
            }
            j = j + 1;
        }
        out push!(sizes[0] * a + b);
        k = k + 1;
    }
    out
}

-- Add a node of def `def`.
fn node(def String) GNode {
    _check();
    if (!hasSynthDef(def)) { _err("no def named '" $ def $ "'"); }
    _nodes push!(def);
    var ws [Dim] = [];
    if (hasSynthDef(def)) { for (c : _outCounts(def, [Int]())) { ws push!(c asDim); } }
    _outWidths push!(ws);
    GNode { _nodes length - 1, def }
}

-- Output k of a node.
fn out(n GNode, k Int) G {
    -- (an unknown def was already reported by node)
    if (hasSynthDef(n.def) && (k < 0 || k >= defPortNames(n.def, true) length)) {
        _err("'" $ n.def $ "' has no output " $ (k toString));
    }
    let ws = _outWidths[n.idx];
    G { 0, n.idx, k, [Float](), (k >= 0 && k < ws length) ? ws[k] : 1 asDim }
}
fn out(n GNode) G = out(n, 0);

-- Feed input `port` of a node. Returns the node, so calls chain.
fn input(n GNode, port Int, x G) GNode {
    if (!hasSynthDef(n.def)) { return n; }
    let count = defPortNames(n.def, false) length;
    if (port < 0 || port >= count) {
        _err("'" $ n.def $ "' has no input " $ (port toString));
        return n;
    }
    if (x.kind == 0) {
        -- An init-only input (initControl) takes a value when the node is
        -- made: from a constant, or an inlet (which is then init-only too).
        let p = defInputs(n.def)[port];
        if (p.initOnly) {
            _err("input '" $ p.name $ "' of '" $ n.def $ "' is init-only: feed it a constant or an inlet, not a node's output");
            return n;
        }
        _links append!([x.a, x.b, n.idx, port]);
    } else if (x.kind == 1) {
        _valueAddrs append!([n.idx, port, x.vals length]);
        _valueData append!(x.vals);
    } else {
        _inletDsts append!([x.a, n.idx, port]);
    }
    n
}

fn input(n GNode, port String, x G) GNode {
    if (!hasSynthDef(n.def)) { return n; }
    let names = defPortNames(n.def, false);
    var i = 0;
    while (i < names length) {
        if (names[i] == port) { return input(n, i, x); }
        i = i + 1;
    }
    _err("'" $ n.def $ "' has no input named '" $ port $ "'");
    n
}

fn _feed(n GNode, args [G]) GNode {
    var i = 0;
    while (i < args length) {
        input(n, i, args[i]);
        i = i + 1;
    }
    n
}

fn _feed(n GNode, named [String: G]) GNode {
    for (k : named keys) { input(n, k, named[k] unwrap); }
    n
}

fn ugenN(def String, sizes [GSize], args [G]) G = nodeN(def, sizes) _feed(args) out;
fn ugenN(def String, sizes [GSize], named [String: G]) G = nodeN(def, sizes) _feed(named) out;
fn ugenN(def String, sizes [GSize]) G = nodeN(def, sizes) out;
fn ugenOutsN(def String, sizes [GSize], args [G]) [G] = nodeN(def, sizes) _feed(args) _outs;
fn ugenOutsN(def String, sizes [GSize], named [String: G]) [G] = nodeN(def, sizes) _feed(named) _outs;

fn _ugenNode(def String, args [G]) GNode {
    let n = node(def);
    var i = 0;
    while (i < args length) {
        input(n, i, args[i]);
        i = i + 1;
    }
    n
}

fn _ugenNode(def String, named [String: G]) GNode {
    let n = node(def);
    for (k : named keys) { input(n, k, named[k] unwrap); }
    n
}

fn _outs(n GNode) [G] {
    let count = defPortNames(n.def, true) length;
    var outs = [G]();
    var k = 0;
    while (k < count) { outs push!(out(n, k)); k = k + 1; }
    outs
}

fn ugen(def String, args [G]) G = _ugenNode(def, args) out;
fn ugen(def String, named [String: G]) G = _ugenNode(def, named) out;
fn ugen(def String) G = node(def) out;
fn ugenOuts(def String, args [G]) [G] = _ugenNode(def, args) _outs;
fn ugenOuts(def String, named [String: G]) [G] = _ugenNode(def, named) _outs;

-- A buffer / sample bank of the graph def, named for introspection (the
-- plugin browser); a node of the graph def's buffer k is the k-th made.
fn buffer(name String) GBuffer {
    _check();
    if (_bufNames contains(name)) { _err("two buffers named '" $ name $ "'"); }
    _bufNames push!(name);
    GBuffer { _bufNames length - 1 }
}
fn sampleBank(name String) GBank {
    _check();
    if (_bankNames contains(name)) { _err("two sample banks named '" $ name $ "'"); }
    _bankNames push!(name);
    GBank { _bankNames length - 1 }
}

-- Bind buffer (bank) `inner` of node n to b. Returns n.
fn bind(n GNode, inner Int, b GBuffer) GNode {
    _check();
    _bufBinds append!([b.id, n.idx, inner]);
    n
}
fn bind(n GNode, inner Int, b GBank) GNode {
    _check();
    _bankBinds append!([b.id, n.idx, inner]);
    n
}
fn bind(n GNode, b GBuffer) GNode = bind(n, 0, b);
fn bind(n GNode, b GBank) GNode = bind(n, 0, b);

-- The same for the node x is an output of. Returns x.
fn _boundNode(x G, what String) Bool {
    if (x.kind != 0) { _err(what $ " bound to something that is not a node's output"); }
    x.kind == 0
}
fn bind(x G, inner Int, b GBuffer) G {
    if (_boundNode(x, "a buffer")) { GNode { x.a, _nodes[x.a] } bind(inner, b); }
    x
}
fn bind(x G, inner Int, b GBank) G {
    if (_boundNode(x, "a sample bank")) { GNode { x.a, _nodes[x.a] } bind(inner, b); }
    x
}
fn bind(x G, b GBuffer) G = bind(x, 0, b);
fn bind(x G, b GBank) G = bind(x, 0, b);

-- Make x an output of the graph def. Returns x.
fn outlet(x G, name String) G {
    _check();
    if (x.kind != 0) {
        _err("outlet '" $ name $ "' must be a node's output");
        return x;
    }
    _outletNames push!(name);
    _outlets append!([x.a, x.b]);
    x
}
fn outlet(x G) G = outlet(x, _outletNames isEmpty ? "out" : "out" $ (_outletNames length toString));

-- Define graph def `name` from what `build` patches. Redefining a name
-- leaves nodes already playing on the old definition. Returns false, with
-- the reason printed, if the graph is not valid; nothing is registered then.
fn defGraph(name String, tags [String], build fn() Void) Bool {
    if (_building) {
        println("defGraph '" $ name $ "': defGraph cannot be nested");
        return false;
    }
    match (reservedDefNameError(name)) {
        Option.some(m): { println("defGraph " $ m); return false; }
        Option.none: {}
    }
    _reset();
    -- the graph def's own arguments and sizes (dims.x)
    var `dimArgs [DimArg] = [];
    var `dimDerived [DimDerived] = [];
    var `dimConds [DimCond] = [];
    var `dimErrors [String] = [];
    var `dimArgValues [Int] = [];
    var `dimFixed Bool = false;
    _building = true;
    build();
    _building = false;
    for (e : `dimErrors) { _err(e); }
    var argNames [String] = [];
    var argInits [Int] = [];
    for (a : `dimArgs) { argNames push!(a.name); argInits push!(a.init); }
    if (!(_errors isEmpty)) {
        for (e : _errors) { println("defGraph '" $ name $ "': " $ e); }
        return false;
    }
    let err = defineGraphRaw(name, _nodes, _links, _valueAddrs, _valueData,
                             _inletNames, _inletDsts, _inletSpecs,
                             _outletNames, _outlets, tags,
                             argNames, argInits, _nodeArgs,
                             _bufNames, _bufBinds, _bankNames, _bankBinds);
    if (err != 0) {
        println("defGraph '" $ name $ "': " $ graphDefError());
        return false;
    }
    true
}

fn defGraph(name String, build fn() Void) Bool = defGraph(name, [String](), build);
