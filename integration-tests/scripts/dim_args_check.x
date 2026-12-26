-- Defs with instantiation arguments compiled as one general body
-- (devplans/DYNAMIC_DIMS_DESIGN.md, step 3): `arg` in the graph function,
-- plain defSynth, any size when a node is made.
--
-- Prints PASS/FAIL lines for the definition and introspection checks, then
-- sets up an NRT render that run_dim_args_test.sh measures: nodes of 1 and
-- 2 channels of "gainD", and a 2 channel node of "pairD" (which takes even
-- sizes only), and a 2 channel node of "holdD" (state: a held pair of
-- values), giving DC 0.18 left, 0.42 right.
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.result.*;
import graphdef as gd;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

-- out = in * gain, `chans` wide
check("define gainD", defSynthChecked(fn() S {
    let n = arg("chans", 2);
    control("in", lspec(-1.0, 1.0, 0.0), n) * control("gain", lspec(0.0, 4.0, 1.0)) |> outlet
}, "gainD") await isOk);

let args = defArgs("gainD");
check("gainD takes chans, default 2", args length == 1 && args[0].name == "chans" && args[0].init == 2);
check("its default ports are 2 wide", defOutputs("gainD")[0].shape == [2] && defInputs("gainD")[0].shape == [2]);
check("5 wide for [5]", defOutputs("gainD", [5])[0].shape == [5] && defInputs("gainD", [5])[0].shape == [5]);
check("13 wide for [13]", defOutputs("gainD", [13])[0].shape == [13]);
check("gain is not widened", defInputs("gainD", [5])[1].shape isEmpty);

-- pairs: a size the def says is even, times a pair of gains
check("define pairD", defSynthChecked(fn() S {
    let n = arg("chans", 2) multipleOf(2);
    control("in", lspec(-1.0, 1.0, 0.0), n) * [1.0, 2.0] vec |> outlet
}, "pairD") await isOk);
check("pairD is 6 wide for [6]", defOutputs("pairD", [6])[0].shape == [6]);
check("pairD has no ports for an odd size", defOutputs("pairD", [3]) isEmpty);

-- a delay line is sized when its node is made: its maximum must be a
-- constant or known then (init rate), never a control's range
fn echoDef(seconds fn() S) GraphFn = fn() S {
    let d = delayVar(seconds() * fs());
    d <- control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 2));
    d vread(control("dt", lspec(0.0, 0.5, 0.1)) * fs(), Interpolation.linear) |> outlet
};
check("a maximum delay known at init is accepted",
    defSynthChecked(echoDef(fn() S { 0.5 asSignal }), "maxInitD") await isOk);
let maxCtl = defSynthChecked(echoDef(fn() S { control("max", lspec(0.0, 1.0, 0.5)) }), "maxCtlD") await;
check("a maximum delay from a control is refused", match (maxCtl) {
    err(m): m contains("maximum delay of a delayVar must be a constant"); ok(_): false; });

-- two arguments: a matrix of gains by a row of inputs
check("define matD", defSynthChecked(fn() S {
    let o = arg("outs", 2);
    let i = arg("ins", 3);
    control("m", lspec(0.0, 1.0, 0.5), matrix(o, i)) * control("in", lspec(-1.0, 1.0, 0.0), i) |> outlet
}, "matD") await isOk);
let margs = defArgs("matD");
check("matD takes outs and ins", margs length == 2 && margs[0].name == "outs" && margs[1].name == "ins" && margs[1].init == 3);
check("matD is 2x3 by default", defOutputs("matD")[0].shape == [2, 3] && defInputs("matD")[1].shape == [3]);
check("matD is 4x5 for [4, 5]", defOutputs("matD", [4, 5])[0].shape == [4, 5] && defInputs("matD", [4, 5])[1].shape == [5]);
check("matD is 2x7 for [2, 7]", defOutputs("matD", [2, 7])[0].shape == [2, 7]);

-- state sized by the argument: one held value a channel, started from a
-- pair of values and fed back through a gain a channel (step 4)
check("define holdD", defSynthChecked(fn() S {
    let n = arg("chans", 2) multipleOf(2);
    let d = delayVar();
    d init(1, [0.02, 0.03] vec);
    let r = d read(1);
    d write(r * control("k", lspec(0.0, 1.0, 1.0), n));
    r outlet
}, "holdD") await isOk);
check("holdD is 6 wide for [6]", defOutputs("holdD", [6])[0].shape == [6]);

-- a graph def passes its argument through, and sizes an inner node by
-- arithmetic on it (step 5): gainD at `chans`, pairD at twice that
check("define wideG", gd.defGraph("wideG", fn() Void {
    let n = gd.arg("chans", 2);
    gd.outlet(gd.ugenN("gainD", [n], [gd.inlet("in")]), "narrow");
    gd.outlet(gd.ugenN("pairD", [n * 2], [gd.inlet("wide")]), "pairs");
}));
check("wideG takes chans", defArgs("wideG") length == 1 && defArgs("wideG")[0].name == "chans" && defArgs("wideG")[0].init == 2);
check("wideG is 2 and 4 wide by default", defOutputs("wideG")[0].shape == [2] && defOutputs("wideG")[1].shape == [4]);
check("wideG is 3 and 6 wide for [3]", defOutputs("wideG", [3])[0].shape == [3] && defOutputs("wideG", [3])[1].shape == [6]
      && defInputs("wideG", [3])[1].shape == [6]);
-- half the size: whole for an even size only
check("define halfG", gd.defGraph("halfG", fn() Void {
    gd.outlet(gd.ugenN("gainD", [gd.arg("chans", 4) // 2], [gd.inlet("in")]));
}));
check("halfG is 3 wide for [6], and has no ports for [5]", defOutputs("halfG", [6])[0].shape == [3] && defOutputs("halfG", [5]) isEmpty);
-- half the size rounded up: whole for every size
check("define ceilG", gd.defGraph("ceilG", fn() Void {
    gd.outlet(gd.ugenN("gainD", [gd.arg("chans", 4) ceilDiv(2)], [gd.inlet("in")]));
}));
check("ceilG is 3 wide for [6] and for [5]", defOutputs("ceilG", [6])[0].shape == [3] && defOutputs("ceilG", [5])[0].shape == [3]);

safetyLimiter(false);
begin();
newNode("gainD", 100, [1]);
setInput(100, "in", 0.05);
connect(100, 0, 0, 0);
newNode("gainD", 101);
setInput(101, "in", [0.05, 0.15]);
setInput(101, "gain", 2.0);
connect(101, 0, 0, 0);
newNode("pairD", 102, [2]);
setInput(102, "in", [0.01, 0.02]);
connect(102, 0, 0, 0);
-- sizes that are not powers of two, and one given by name; not connected
newNode("gainD", 103, [5]);
newNode("gainD", 104, ["chans": 13]);
newNode("pairD", 105, [6]);
newNode("matD", 106, [4, 5]);
newNode("matD", 107, ["ins": 7]);
newNode("holdD", 108);
connect(108, 0, 0, 0);
newNode("holdD", 109, [6]);
newNode("wideG", 111, [3]);
newNode("halfG", 112, [6]);
check("the bundle is accepted", sched(0) == 0);

println("-- the next two bundles are refused --");
begin();
newNode("pairD", 110, [3]);
check("an odd size is refused by pairD", sched(0) != 0);
begin();
newNode("gainD", 110, ["width": 2]);
check("an unknown argument name is refused", sched(0) != 0);
begin();
newNode("halfG", 110, [5]);
check("halfG refuses an odd size", sched(0) != 0);
