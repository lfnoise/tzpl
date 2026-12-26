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
--                          those of the first inner input it feeds.
--   control(name, lo, hi, init)      an inlet with its own (linear) spec;
--   controlExp(name, lo, hi, init)   exponential.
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
}

-- A size for an inner node: a Dim (a constant, an argument of the graph
-- def, or arithmetic on them).
type GSize = Dim;

-- A node of the graph being built.
struct GNode {
    idx Int,
    def String,
}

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
}

fn _err(msg String) Void { _errors push!(msg); }

fn _check() Void {
    if (!_building) { _err("used outside defGraph"); }
}

-- A constant.
fn g(x Float) G = G { 1, 0, 0, [x] };
fn g(x Int) G = G { 1, 0, 0, [x toFloat] };
fn g(xs [Float]) G = G { 1, 0, 0, xs };

fn _addInlet(name String, hasSpec Bool, lo Float, hi Float, init Float, warp Int) G {
    _check();
    if (_inletNames contains(name)) { _err("inlet '" $ name $ "' declared twice"); }
    _inletNames push!(name);
    _inletSpecs append!([hasSpec ? 1.0 : 0.0, lo, hi, init, warp toFloat]);
    G { 2, _inletNames length - 1, 0, [Float]() }
}

fn inlet(name String) G = _addInlet(name, false, 0.0, 0.0, 0.0, 0);
fn control(name String, lo Float, hi Float, init Float) G = _addInlet(name, true, lo, hi, init, 1);
fn controlExp(name String, lo Float, hi Float, init Float) G = _addInlet(name, true, lo, hi, init, 2);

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

-- Add a node of def `def`.
fn node(def String) GNode {
    _check();
    if (!hasSynthDef(def)) { _err("no def named '" $ def $ "'"); }
    _nodes push!(def);
    GNode { _nodes length - 1, def }
}

-- Output k of a node.
fn out(n GNode, k Int) G {
    -- (an unknown def was already reported by node)
    if (hasSynthDef(n.def) && (k < 0 || k >= defPortNames(n.def, true) length)) {
        _err("'" $ n.def $ "' has no output " $ (k toString));
    }
    G { 0, n.idx, k, [Float]() }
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
    while (k < count) { outs push!(G { 0, n.idx, k, [Float]() }); k = k + 1; }
    outs
}

fn ugen(def String, args [G]) G = _ugenNode(def, args) out;
fn ugen(def String, named [String: G]) G = _ugenNode(def, named) out;
fn ugen(def String) G = node(def) out;
fn ugenOuts(def String, args [G]) [G] = _ugenNode(def, args) _outs;
fn ugenOuts(def String, named [String: G]) [G] = _ugenNode(def, named) _outs;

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
                             argNames, argInits, _nodeArgs);
    if (err != 0) {
        println("defGraph '" $ name $ "': " $ graphDefError());
        return false;
    }
    true
}

fn defGraph(name String, build fn() Void) Bool = defGraph(name, [String](), build);
