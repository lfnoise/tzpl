-- graphugens (lang/modules/graphugens.x): run by run_graphugens_test.sh.
--
-- Each case is a graph def written with graphugens' wrappers and the same
-- graph written by hand with graphdef's ugen / ugenN and the inputs by name;
-- the hand one is played negated on the same bus, so the render must be
-- exactly silent (TZPL_GU_MODE=null), and is not without it (sine). Since
-- the hand graphs name every input, a wrapper feeding the wrong port, or
-- making its node the wrong width, does not null.
--   w1  inlet("in", 2) rlpf(sinosc(rate) * 600 + 900, 0.2) tanh * 0.5:
--       operators, a filter, widths 1 and 2
--   w2  a 3-wide source times [0.5, 0.25] (6 wide), lag(x, u, d) (u_lag_3),
--       svf's outputs
--   w3  arg("chans") wide, made with 3: comb with cubic interpolation,
--       combn, delay with linear, the ring sizes from an inlet (init-only)
-- Then, within 1e-3: w1 against the same patch compiled by defSynth (the
-- graph passes the modulated cutoff between nodes as f32, so the filter's
-- coefficients round differently from the fused def's).
-- And a refusal: a node's output into a maximum delay.
-- (synthdef's S functions and graphugens' G ones are told apart by their
-- argument types)
import synthdef.*;
import common_ugens.*;
import filters.*;
import synthc.compile.*;
import audio_engine.*;
import ugenlib.entry.*;
import ugenlib.manifest.*;
import ugenlib.gen.*;
import graphugens.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

-- the shape of the first port in `ps` ([-1] if there is none)
fn shape0(ps [DefPort]) [Int] = ps isEmpty ? [-1] : ps[0].shape;

let mode = match (getEnv("TZPL_GU_MODE")) {
    Option.some(s): s;
    Option.none: "null";
};

-- the library defs the cases use (the whole library takes minutes)
let want = ["add", "sub", "mul", "neg", "sinosc", "rlpf", "tanh", "lag_3", "svf", "combc", "combn", "delayl"];
var es [UEntry] = [];
for (e : libraryEntries()) { if (want contains(e.name)) { es push!(e); } }
check("the library defs used are defined", defineLibrary(es) await isEmpty);

-- sources: ordinary defs
defSynth(fn() S { [110.0, 173.0] asSignal lfsaw * 0.3 |> outlet }, "gusrc2") await;
defSynth(fn() S { [97.0, 131.0, 211.0] asSignal lfsaw * 0.3 |> outlet }, "gusrc3") await;
-- n saws, their frequencies 100 x g + 90 (n wide whatever g is)
defSynth(fn() S { let n = arg("chans", 3); inlet(FLOAT32, n, "g") * 100.0 + 90.0 |> lfsaw * 0.3 |> outlet },
         "gusrcN", [[1]]) await;

check("define w1", defGraph("w1", fn() Void {
    let rate = control("rate", 0.1, 20.0, 4.0);
    let fc = sinosc(rate) * 600.0 + 900.0;
    inlet("in", 2) rlpf(fc, 0.2) tanh * 0.5 |> outlet;
}));
check("define w1h", defGraph("w1h", fn() Void {
    let rate = control("rate", 0.1, 20.0, 4.0);
    let s = ugen("u_sinosc", ["fm": rate]);
    let fc = ugen("u_add", ["a": ugen("u_mul", ["a": s, "b": g(600.0)]), "b": g(900.0)]);
    let y = ugenN("u_rlpf", [dim(2)], ["in": inlet("in"), "freq": fc, "rq": g(0.2)]);
    let t = ugenN("u_tanh", [dim(2)], ["in": y]);
    ugenN("u_neg", [dim(2)], ["in": ugenN("u_mul", [dim(2)], ["a": t, "b": g(0.5)])]) outlet;
}));
check("w1 is 2 wide", shape0(defOutputs("w1")) == [2]);

check("define w2", defGraph("w2", fn() Void {
    let x = ugen("gusrc3");
    let y = x * [0.5, 0.25];
    let z = y lag(0.01, 0.05);
    let (lp, hp, bp, nt) = z svf(800.0, 0.5);
    lp + bp |> outlet;
}));
check("define w2h", defGraph("w2h", fn() Void {
    let y = ugenN("u_mul", [dim(6)], ["a": ugen("gusrc3"), "b": g([0.5, 0.25])]);
    let z = ugenN("u_lag_3", [dim(6)], ["x": y, "u": g(0.01), "d": g(0.05)]);
    let f = nodeN("u_svf", [dim(6)]) input("x", z) input("freq", g(800.0)) input("rq", g(0.5));
    ugenN("u_neg", [dim(6)], ["in": ugenN("u_add", [dim(6)], ["a": f out(0), "b": f out(2)])]) outlet;
}));
check("w2 is 6 wide", shape0(defOutputs("w2")) == [6]);

check("define w3", defGraph("w3", fn() Void {
    let n = arg("chans", 2);
    let x = ugenN("gusrcN", [n], [g([1.0, 1.6, 2.7])]);
    let maxT = inlet("maxT");
    let a = x comb(0.004, maxT, 0.3, Interpolation.cubic);
    let b = x combn(0.003, 0.2);
    let c = x delay(0.002, maxT, Interpolation.linear);
    a + b + c |> outlet;
}));
check("define w3h", defGraph("w3h", fn() Void {
    let n = arg("chans", 2);
    let x = ugenN("gusrcN", [n], [g([1.0, 1.6, 2.7])]);
    let maxT = inlet("maxT");
    let a = ugenN("u_combc", [n], ["in": x, "delayTime": g(0.004), "maxDelayTime": maxT, "decayTime": g(0.3)]);
    let b = ugenN("u_combn", [n], ["in": x, "delayTime": g(0.003), "decayTime": g(0.2)]);
    let c = ugenN("u_delayl", [n], ["in": x, "delayTime": g(0.002), "maxDelayTime": maxT]);
    let s = ugenN("u_add", [n], ["a": ugenN("u_add", [n], ["a": a, "b": b]), "b": c]);
    ugenN("u_neg", [n], ["in": s]) outlet;
}));
check("w3 made with 3 is 3 wide", shape0(defOutputs("w3", [3])) == [3]);
let w3ins = defInputs("w3");
check("w3's maxT inlet is init-only", w3ins length == 1 && w3ins[0].initOnly);

-- refused
check("a node's output into a maximum delay is refused", !defGraph("wbad", fn() Void {
    let x = ugen("gusrc2");
    x comb(0.004, sinosc(g(1.0)), 0.3, Interpolation.cubic) outlet;   -- g(): sinosc(1.0) is synthdef's here
}));

-- the defSynth version of w1, negated, for the tolerance check
defSynth(fn() S {
    let rate = control("rate", lspec(0.1, 20.0, 4.0));
    let fc = sinosc(rate) * 600.0 + 900.0;
    -(inlet(FLOAT32, 2, "in") rlpf(fc, 0.2) tanh * 0.5) |> outlet
}, "w1s") await;

safetyLimiter(false);
begin();
if (mode == "near") {
    -- w1 against defSynth's: another compile of the same math
    newNode("gusrc2", 300);
    newNode("w1", 100); connect(300, 0, 100, 1); connect(100, 0, 0, 0);
    newNode("w1s", 200); connect(300, 0, 200, 1); connect(200, 0, 0, 0);
} else {
    -- each hand graph right after its wrapper graph: the bus sums in that
    -- order, so each pair cancels exactly before the next is added
    let refs = mode == "null";
    newNode("gusrc2", 300);
    newNode("w1", 100); connect(300, 0, 100, 1); connect(100, 0, 0, 0);
    if (refs) { newNode("w1h", 200); connect(300, 0, 200, 1); connect(200, 0, 0, 0); }
    newNode("w2", 101); connect(101, 0, 0, 0);
    if (refs) { newNode("w2h", 201); connect(201, 0, 0, 0); }
    newNode("w3", 102, [3], ["maxT": 0.01]); connect(102, 0, 0, 0);
    if (refs) { newNode("w3h", 202, [3], ["maxT": 0.01]); connect(202, 0, 0, 0); }
}
check("the bundle is accepted", sched(0) == 0);
