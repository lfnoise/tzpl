-- Init-only inputs (synthdef's initControl): read once, when the node is
-- made, from the value newNode gives (else the spec's init); bundles that
-- set or connect one later are refused (errInitOnlyInput).
--
-- Prints PASS/FAIL lines, then sets up an NRT render (96 kHz, 2 channels)
-- that run_init_only_test.sh measures. Into both channels:
--   icD made with maxT 0.05 s, dt 0.04 s, fed 1 for the first 0.01 s (960
--     samples): a pulse of 1 over [3840, 4800). The ring holds 0.05 s.
--     Sized from the spec's init, 0.001 s, it would hold 256 samples, and
--     the read (0 while the delay is longer than what was written, then
--     the wrapped, recent zeros) would lose the pulse. A pulse, not a step:
--     a constant input would come out on time from any ring.
--   icG (a graph def whose inlets feed icD's maxT and off) made with maxT
--     0.03 s, dt 0.02 s, fed the same: a pulse over [1920, 2880).
--   icD made with off [0.25, -0.5], and icG made with off 0.125 (to both
--     channels): a constant 0.375 on channel 0, -0.375 on channel 1.
--   icS, whose delay state starts from the ordinary control "start" (spec
--     init 0.25) and holds it, so its output is start's value at init:
--     made with start 0.0625; in icSG (start from an inlet) made with
--     start 0.03125; and in icSL, where start is linked from another inner
--     node, which init does not see (the link is wired after init), so it
--     reads the default, 0.25. Together 0.34375, to both channels. A later
--     setInput on start is accepted and changes nothing.
-- So channel 0 is 0.71875, 1.71875 during each pulse; channel 1 is 0.75
-- lower throughout.
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.result.*;
import graphdef as gd;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

-- out = (in delayed by dt seconds) + off, 2 channels; the ring is sized
-- from maxT, which is init-only
check("define icD", defSynthChecked(fn() S {
    let maxT = initControl("maxT", lspec(0.0, 1.0, 0.001));
    let off = initControl("off", lspec(-1.0, 1.0, 0.0), 2);
    let d = delayVar(maxT * fs());
    d <- control("in", lspec(-1.0, 1.0, 0.0));
    let dt = control("dt", lspec(0.0, 1.0, 0.0));
    d vread(dt * fs(), Interpolation.linear) + off |> outlet
}, "icD") await isOk);

let ins = defInputs("icD");
check("maxT and off are init-only; in and dt are not",
    ins length == 4 && ins[0].initOnly && ins[1].initOnly && !ins[2].initOnly && !ins[3].initOnly);

-- an inner init-only input fed by inlets: the graph def's inlets are
-- init-only too
check("define icG", gd.defGraph("icG", fn() Void {
    gd.ugen("icD", ["maxT": gd.inlet("maxT"), "off": gd.inlet("off"), "in": gd.inlet("in"),
                    "dt": gd.control("dt", 0.0, 1.0, 0.0)]) gd.outlet;
}));
let gins = defInputs("icG");
check("icG's maxT and off inlets are init-only",
    gins length == 4 && gins[0].initOnly && gins[1].initOnly && !gins[2].initOnly);

-- an init-only input cannot be fed by another node's output
check("a graph def linking a node into an init-only input is refused", !gd.defGraph("icBad", fn() Void {
    let src = gd.ugen("icD", ["in": gd.inlet("in")]);
    gd.ugen("icD", ["maxT": src]) gd.outlet;
}));
check("so icBad is not defined", !hasSynthDef("icBad"));

-- out = start's value when the node was made, 2 channels
check("define icS", defSynthChecked(fn() S {
    let start = control("start", lspec(-1.0, 1.0, 0.25), 2);
    let d = delayVar() init(1, start);
    d write(d read(1));
    d read(1) outlet
}, "icS") await isOk);
check("define icSG", gd.defGraph("icSG", fn() Void {
    gd.ugen("icS", ["start": gd.inlet("start")]) gd.outlet;
}));
check("define icSL", gd.defGraph("icSL", fn() Void {
    gd.ugen("icS", ["start": gd.ugen("icD", ["in": gd.inlet("in")])]) gd.outlet;
}));

safetyLimiter(false);
begin();
newNode("icD", 100, [Int](), ["maxT": [0.05], "dt": [0.04]]);
setInput(100, "in", 1.0);
connect(100, 0, 0, 0);
newNode("icD", 101, [Int](), ["off": [0.25, -0.5]]);
connect(101, 0, 0, 0);
newNode("icG", 102, [Int](), ["maxT": 0.03, "dt": 0.02]);
setInput(102, "in", 1.0);
connect(102, 0, 0, 0);
newNode("icG", 103, [Int](), ["off": 0.125]);
connect(103, 0, 0, 0);
newNode("icS", 105, [Int](), ["start": 0.0625]);
connect(105, 0, 0, 0);
newNode("icSG", 106, [Int](), ["start": 0.03125]);
connect(106, 0, 0, 0);
newNode("icSL", 107);
connect(107, 0, 0, 0);
check("the bundle is accepted", sched(0) == 0);
begin();
setInput(100, "in", 0.0);
setInput(102, "in", 0.0);
setInput(105, "start", 0.5);
setInput(106, "start", 0.5);
check("the inputs return to 0 at 0.01 s", sched(0, 0, 0.01) == 0);

println("-- the next bundles are refused --");
begin();
setInput(100, "maxT", 0.5);
check("setInput on an init-only input is refused", sched(0) != 0);
begin();
setInput(102, "off", 0.5);
check("setInput on a graph def's init-only inlet is refused", sched(0) != 0);
begin();
connect(101, 0, 100, 1);
check("connect into an init-only input is refused", sched(0) != 0);
begin();
newNode("icD", 104, [Int](), ["nope": 1.0]);
check("an initial value for an input the def does not have is refused", sched(0) != 0);
begin();
setInput(100, "dt", 0.04);
check("setInput on an ordinary input is still accepted", sched(0) == 0);
