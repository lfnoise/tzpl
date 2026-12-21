-- The ugen library (lang/modules/ugenlib): run by run_ugenlib_test.sh.
--
-- TZPL_UGENLIB_MODE:
--   guard  (without TZPL_UGENLIB_GEN) u_ names are refused by defSynth and
--          defGraph; other names are not.
--   null   (with TZPL_UGENLIB_GEN=1) define the library, check every def's
--          ports against the manifest, then play three graph defs patched
--          from library defs, each with the same expression compiled as one
--          fused def, negated, on the same bus: the render must be silent.
--   sine   the same without the fused defs: the render is not silent.
--
-- The three cases, at widths 1, 2 and 3 (3 has no specialised body, so it
-- runs the general body):
--   c1  src1 -> u_rlpf, its freq from u_mul(400, 2) (a constant output
--       feeding a control) -> u_tanh
--   c2  src2 -> u_crossover, its hi output -> u_sin
--   c3  src3 -> u_peakEQ -> u_mul(0.5)
-- The fused defs take their parameters as controls, set to the same values,
-- and their source through an inlet from their own source node, so both
-- sides compile the same filter (a source inlined into a fused def can be
-- folded into the filter's coefficients, which rounds differently).
--
-- TZPL_UGENLIB_MODE=ref plays only the fused defs, and TZPL_UGENLIB_CASES
-- (default "123") picks the cases: for looking at one side or one case.
import synthdef.*;
import common_ugens.*;
import filters.*;
import synthc.compile.*;
import audio_engine.*;
import graphdef as gd;
import ugenlib.manifest.*;
import ugenlib.gen.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

let mode = match (getEnv("TZPL_UGENLIB_MODE")) {
    Option.some(s): s;
    Option.none: "null";
};
-- which cases to play (debugging): "123" by default
let cases = match (getEnv("TZPL_UGENLIB_CASES")) {
    Option.some(s): s;
    Option.none: "123";
};

fn src(k Int) S = [110.0, 173.0, 251.0] take(k) asSignal lfsaw * 0.3;

fn checkPorts(e UEntry) Bool {
    let name = e libDefName;
    if (!hasSynthDef(name)) { return false; }
    let ins = defInputs(name);
    let outs = defOutputs(name);
    if (ins length != e.ins length || outs length != e.outs length) { return false; }
    var i = 0;
    while (i < ins length) {
        let want = e.ins[i];
        let hasSpec = match (want.spec) { Option.some(_): true; Option.none: false; };
        if (ins[i].name != want.name || ins[i].hasSpec != hasSpec || !(ins[i].shape isEmpty)) { return false; }
        i = i + 1;
    }
    i = 0;
    while (i < outs length) {
        if (outs[i].name != e.outs[i] || !(outs[i].shape isEmpty)) { return false; }
        i = i + 1;
    }
    defArgs(name) length == 1 && defArgs(name)[0].name == "chans" && defArgs(name)[0].init == 1
}

if (mode == "guard") {
    let thru = fn() S { inlet(FLOAT32, 1, "in") outlet };
    match (defSynthChecked(thru, "u_mine") await) {
        ok(_): check("defSynth refuses a u_ name", false);
        err(m): check("defSynth refuses a u_ name (%^)" fmt(m), m contains("reserved for the ugen library"));
    }
    match (defSynthChecked(thru, "u_mine", [[1]]) await) {
        ok(_): check("defSynth with sizes refuses a u_ name", false);
        err(m): check("defSynth with sizes refuses a u_ name", m contains("reserved"));
    }
    check("defGraph refuses a u_ name",
          !gd.defGraph("u_mine", fn() Void { gd.ugen("+", [gd.g(1.0)]) gd.outlet; }));
    check("nothing named u_mine was registered", !hasSynthDef("u_mine"));
    match (defSynthChecked(thru, "uMine") await) {
        ok(_): check("other names are allowed", hasSynthDef("uMine"));
        err(m): check("other names are allowed (" $ m $ ")", false);
    }
} else {
    let entries = libraryEntries();
    let failed = defineLibrary(entries) await;
    check("the library defines all %^ defs" fmt(entries length), failed isEmpty);
    var bad [String] = [];
    for (e : entries) { if (!(e checkPorts)) { bad push!(e libDefName); } }
    check("every def has the manifest's ports and a chans argument (wrong: %^)" fmt(bad toString), bad isEmpty);

    -- the sources, ordinary defs
    for (k : [1, 2, 3]) { defSynth(fn() S { src(k) outlet }, "ulsrc" $ k toString) await; }

    -- the graph defs, from library defs
    check("define c1", gd.defGraph("c1", fn() Void {
        let f = gd.ugen("u_mul", [gd.g(400.0), gd.g(2.0)]);
        let y = gd.ugen("u_rlpf", [gd.ugen("ulsrc1"), f, gd.g(0.3)]);
        gd.ugen("u_tanh", [y]) gd.outlet;
    }));
    check("define c2", gd.defGraph("c2", fn() Void {
        let x = gd.ugenOutsN("u_crossover", [gd.dim(2)], [gd.ugen("ulsrc2"), gd.g(600.0)]);
        gd.ugenN("u_sin", [gd.dim(2)], [x[1]]) gd.outlet;
    }));
    check("define c3", gd.defGraph("c3", fn() Void {
        let y = gd.ugenN("u_peakEQ", [gd.dim(3)], [gd.ugen("ulsrc3"), gd.g(1500.0), gd.g(6.0), gd.g(1.0)]);
        gd.ugenN("u_mul", [gd.dim(3)], [y, gd.g(0.5)]) gd.outlet;
    }));
    let c3outs = defOutputs("c3");
    check("c3 is 3 channels wide", c3outs length == 1 && c3outs[0].shape == [3]);
    let lp3 = defInputs("u_rlpf", [3]);
    check("u_rlpf made for 3 channels has 3-channel ports", lp3 length == 3 && lp3[1].shape == [3]);

    let fq = espec(10.0, 20000.0, 1000.0);
    let lin = lspec(-48.0, 48.0, 0.0);
    defSynth(fn() S {
        -(inlet(FLOAT32, 1, "in") rlpf(control("freq", fq), control("rq", lspec(0.0, 2.0, 0.3))) tanh) |> outlet
    }, "r1") await;
    defSynth(fn() S {
        let (lo, hi) = inlet(FLOAT32, 2, "in") crossover(control("freq", fq));
        -(hi sin) |> outlet
    }, "r2") await;
    -- c3 runs u_peakEQ's general body (no body for 3 channels), which runs
    -- the filter as the plain recurrence; so is r3, a general body too
    -- (a fixed 3-channel def would take the block state space).
    defSynth(fn() S {
        -(inlet(FLOAT32, arg("chans", 3), "in")
          peakEQ(control("freq", fq), control("db", lin), control("bw", lspec(0.0, 8.0, 1.0)))
          * control("k", lspec(0.0, 1.0, 0.5))) |> outlet
    }, "r3", [[1]]) await;

    safetyLimiter(false);
    begin();
    let refs = mode == "null" || mode == "ref";
    let libs = mode != "ref";
    if (cases contains("1")) {
        if (libs) {
            newNode("c1", 100);
            connect(100, 0, 0, 0);
        }
        if (refs) {
            newNode("ulsrc1", 300);
            newNode("r1", 200);
            connect(300, 0, 200, 0);
            setInput(200, "freq", 800.0);
            setInput(200, "rq", 0.3);
            connect(200, 0, 0, 0);
        }
    }
    if (cases contains("2")) {
        if (libs) {
            newNode("c2", 101);
            connect(101, 0, 0, 0);
        }
        if (refs) {
            newNode("ulsrc2", 301);
            newNode("r2", 201);
            connect(301, 0, 201, 0);
            setInput(201, "freq", 600.0);
            connect(201, 0, 0, 0);
        }
    }
    if (cases contains("3")) {
        if (libs) {
            newNode("c3", 102);
            connect(102, 0, 0, 0);
        }
        if (refs) {
            newNode("ulsrc3", 302);
            newNode("r3", 202);
            connect(302, 0, 202, 0);
            setInput(202, "freq", 1500.0);
            setInput(202, "db", 6.0);
            setInput(202, "bw", 1.0);
            setInput(202, "k", 0.5);
            connect(202, 0, 0, 0);
        }
    }
    check("the bundle is accepted", sched(0) == 0);
}
