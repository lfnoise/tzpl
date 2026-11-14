-- Defs with instantiation arguments (synthc/compile.x defSynthArgs): one def,
-- several sizes, the size chosen when a node is made.
--
-- Prints PASS/FAIL lines for the definition and introspection checks, then
-- sets up an NRT render that run_node_args_test.sh measures: a 1 channel and
-- a 2 channel node of the same def "gainN", and a 1 channel node of a graph
-- def around it, giving DC 0.17 left, 0.37 right.
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.result.*;
import graphdef as gd;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

-- out = in * gain, `chans` wide.
let gainN = fn(a [Int]) S {
    control("in", lspec(-1.0, 1.0, 0.0), a[0]) * control("gain", lspec(0.0, 4.0, 1.0)) |> outlet
};

check("define gainN", defSynthArgsChecked(gainN, "gainN", [("chans", 2)], [[1], [2], [4]]) await isOk);

let args = defArgs("gainN");
check("gainN takes chans, default 2", args length == 1 && args[0].name == "chans" && args[0].init == 2);
check("its default ports are 2 wide", defOutputs("gainN")[0].shape == [2] && defInputs("gainN")[0].shape == [2]);
check("4 wide for [4]", defOutputs("gainN", [4])[0].shape == [4] && defInputs("gainN", [4])[0].shape == [4]);
check("a scalar for [1]", defOutputs("gainN", [1])[0].shape isEmpty);
check("gain is not widened", defInputs("gainN", [4])[1].shape isEmpty);
check("no ports for a size it was not built for", defOutputs("gainN", [3]) isEmpty);
check("an ordinary def takes no arguments", defArgs("sinosc") isEmpty);

-- a voice count
let voxN = fn(a [Int]) S {
    voicer(a[0], fn() S {
        sinosc(noteParam("freq", espec(20.0, 20000.0, 440.0))) * linen(gate(), 0.01, 0.05)
    }) sum |> outlet
};
check("define voxN", defSynthArgsChecked(voxN, "voxN", [("voices", 4)], [[1], [8]]) await isOk);
let vargs = defArgs("voxN");
check("voxN takes voices, default 4", vargs length == 1 && vargs[0].name == "voices" && vargs[0].init == 4);
check("notes has a row per voice", defInputs("voxN")[0].shape[0] == 4 && defInputs("voxN", [8])[0].shape[0] == 8);

-- a graph def that passes its own argument to an inner node
check("define gN", gd.defGraph("gN", fn() Void {
    let n = gd.arg("chans", 2);
    gd.outlet(gd.ugenN("gainN", [n], [gd.inlet("in"), gd.g(2.0)]));
}));
check("gN takes chans, default 2", defArgs("gN") length == 1 && defArgs("gN")[0].name == "chans"
      && defArgs("gN")[0].init == 2 && defOutputs("gN")[0].shape == [2]);
check("gN is 4 wide for [4], and has no size 3",
      defOutputs("gN", [4])[0].shape == [4] && defInputs("gN", [4])[0].shape == [4] && defOutputs("gN", [3]) isEmpty);
check("a constant size", gd.defGraph("g4", fn() Void {
    gd.outlet(gd.ugenN("gainN", [gd.dim(4)], [gd.inlet("in")]));
}) && defOutputs("g4")[0].shape == [4] && defArgs("g4") isEmpty);
println("-- the next definition is refused, with a reason --");
check("a size the inner def has no body for is refused", !gd.defGraph("badG", fn() Void {
    gd.outlet(gd.ugenN("gainN", [gd.dim(3)], [gd.inlet("in")]));
}));

println("-- the next two definitions are refused, with reasons --");
let r1 = defSynthArgsChecked(fn(a [Int]) S {
    a[0] > 1 ? (control("x", lspec(0.0, 1.0, 0.0)) |> outlet) : (control("y", lspec(0.0, 1.0, 0.0)) |> outlet)
}, "badN", [("n", 1)], [[2]]) await;
match (r1) { err(msg): println(msg); ok(_): {} }
check("ports that differ in more than shape are refused", r1 isErr);
let r2 = defSynthArgsChecked(gainN, "badN", [("chans", 2)], [[1, 2]]) await;
match (r2) { err(msg): println(msg); ok(_): {} }
check("a variant with the wrong number of arguments is refused", r2 isErr);
check("nothing was registered by the refused ones", !hasSynthDef("badN"));

safetyLimiter(false);
begin();
newNode("gainN", 100, [1]);
setInput(100, "in", 0.05);
connect(100, 0, 0, 0);
newNode("gainN", 101);
setInput(101, "in", [0.05, 0.15]);
setInput(101, "gain", 2.0);
connect(101, 0, 0, 0);
newNode("gainN", 102, ["chans": 4]);
newNode("voxN", 103, [8]);
newNode("voxN", 104, ["voices": 1]);
newNode("gN", 105, [1]);
setInput(105, "in", 0.01);
connect(105, 0, 0, 0);
newNode("gN", 106, ["chans": 4]);
check("the bundle is accepted", sched(0) == 0);

-- play with arguments: 4 channels of 0.0 into the output, by position and by name
let pid = play("gainN", [4]);
check("play with arguments", defInputs("gainN", [4]) length == 2 && pid >= 1000);
check("play with named arguments", play("gainN", ["chans": 1]) == pid + 1);

println("-- the next four bundles are refused --");
begin();
newNode("gN", 110, [3]);
check("a graph def size its inner def has no body for is refused", sched(0) != 0);
begin();
newNode("gainN", 110, [3]);
check("a size it was not built for is refused", sched(0) != 0);
begin();
newNode("gainN", 110, ["width": 2]);
check("an unknown argument name is refused", sched(0) != 0);
begin();
newNode("voxN", 110, [2]);
check("a voice count it was not built for is refused", sched(0) != 0);
