-- Graph defs from the language (graphdef.x): a graph of registered defs,
-- defined once and played as one node.
--
-- Prints PASS/FAIL lines for the definition checks, then sets up an NRT
-- render that run_graphdef_test.sh measures:
--
--   "so"    y = x * k + c over the built-in "*" and "+", with x = 0.1, k from
--           its control spec (3) and c = 0.05: flat DC 0.35.
--   "tone"  a sinosc inside a graph def.
--
-- TZPL_GRAPHDEF_MODE=null also plays the same sinosc patched flat and
-- inverted, so the two sines cancel and only the DC is left -- the subgraph
-- sine is sample-identical to the flat one. =sine leaves the flat one out,
-- which shows the null is not just silence.
import audio_engine.*;
import graphdef.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

check("define so", defGraph("so", fn() Void {
    let prod = ugen("*", [inlet("x"), control("k", 0.0, 10.0, 3.0)]);
    ugen("+", ["a": prod, "b": inlet("c")]) outlet;
}));

let ins = defInputs("so");
let outs = defOutputs("so");
check("so is a def", hasSynthDef("so") && listSynthDefs() contains("so"));
check("so has inlets x, k, c",
      ins length == 3 && ins[0].name == "x" && ins[1].name == "k" && ins[2].name == "c");
check("k carries its spec", ins[1].hasSpec && ins[1].init == 3.0 && ins[1].hi == 10.0);
check("x takes the inner input's shape", ins[0].shape == [2] && !ins[0].hasSpec);
check("so has one stereo outlet", outs length == 1 && outs[0].name == "out" && outs[0].shape == [2]);

check("define tone", defGraph("tone", ["test"], fn() Void {
    ugen("sinosc", [control("freq", 20.0, 20000.0, 440.0), g(0.25)]) outlet;
}));

-- a loop: make the node, then feed it from itself
check("a loop is accepted", defGraph("integ", fn() Void {
    let sum = node("+");
    sum input(0, inlet("in")) input(1, sum out);
    sum out outlet;
}));

println("-- the next five definitions are refused, with reasons --");
check("unknown def refused", !defGraph("bad", fn() Void { ugen("nope") outlet; }));
check("unknown input name refused", !defGraph("bad", fn() Void { ugen("+", ["zz": g(1.0)]) outlet; }));
check("two sources into one input refused", !defGraph("bad", fn() Void {
    node("+") input(0, g(1.0)) input(0, g(2.0)) out outlet;
}));
check("no outlet refused", !defGraph("bad", fn() Void { ugen("+", [g(1.0)]); }));
check("a graph def inside a graph def refused", !defGraph("bad", fn() Void { ugen("so", [g(1.0)]) outlet; }));
check("nothing was registered by the refused ones", !hasSynthDef("bad"));

let mode = match (getEnv("TZPL_GRAPHDEF_MODE")) {
    Option.some(s): s;
    Option.none: "null";
};

safetyLimiter(false);
begin();
newNode("so", 100);
setInput(100, "x", 0.1);
setInput(100, "c", 0.05);
connect(100, 0, 0, 0);
newNode("tone", 101);
connect(101, 0, 0, 0);
if (mode == "null") {
    newNode("sinosc", 102);
    setInput(102, 0, 440.0);
    setInput(102, 1, 0.25);
    newNode("*", 103);
    connect(102, 0, 103, 0);
    setInput(103, 1, -1.0);
    connect(103, 0, 0, 0);
}
check("the bundle is accepted", sched(0) == 0);
