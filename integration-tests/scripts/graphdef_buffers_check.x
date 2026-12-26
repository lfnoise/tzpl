-- Buffers, sample banks and voices in graph defs: run by
-- run_graphdef_buffers_test.sh, one case per TZPL_GB_MODE.
--   values  two readers (u_bufRdN, u_bufRd) bound to one buffer of the graph
--           def, filled through the graph def's node: [1, 2, 3, 4] read at
--           [0, 1] and [2, 3] gives r1 + 10 r2 = [31, 42]
--   osc     two oscillators sharing a wavetable through the graph def,
--           against the same two in a defSynth with a buffer each, negated:
--           null
--   bank    a voiced graph def: u_smpPerc (a whole def) with its notes as the
--           graph def's and its bank bound to the graph def's; a note
--   bankref the same note on smpPerc compiled by defSynth (the runner
--           compares the two renders sample for sample)
-- And refusals: a bank bound to a def without one.
import synthdef.*;
import common_ugens.*;
import instruments.*;
import wavetables.*;
import synthc.compile.*;
import audio_engine.*;
import ugenlib.entry.*;
import ugenlib.manifest.*;
import ugenlib.gen.*;
import graphugens.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

let mode = match (getEnv("TZPL_GB_MODE")) { Option.some(s): s; Option.none: "values"; };
let fixture = match (getEnv("TZPL_GB_FIXTURE")) { Option.some(s): s; Option.none: "/tmp/gb_fix.wav"; };

let want = ["add", "mul", "bufRd", "bufRdN", "osc"];
var es [UEntry] = [];
for (e : libraryEntries()) { if (want contains(e.name)) { es push!(e); } }
check("the library defs used are defined", defineLibrary(es) await isEmpty);

check("define gbv", defGraph("gbv", fn() Void {
    let wave = buffer("wave");
    let r1 = vread(wave, g([0.0, 1.0]), Interpolation.none);
    let r2 = vread(wave, g([2.0, 3.0]));
    r1 + r2 * 10.0 |> outlet;
}));

check("define gbo", defGraph("gbo", fn() Void {
    let wave = buffer("wave");
    osc(wave, control("f1", 20.0, 2000.0, 220.0)) + osc(wave, control("f2", 20.0, 2000.0, 331.0)) |> outlet;
}));
-- the same in one def, with a buffer each and negated by k (no fused
-- negation: see ugenlib_check.x)
defSynth(fn() S {
    let p = control("pm", lspec(0.0, 1.0, 0.0));
    let k = control("k", lspec(-1.0, 1.0, 1.0));
    let a = bufferVar() osc(control("f1", espec(20.0, 2000.0, 220.0)), p);
    let b = bufferVar() osc(control("f2", espec(20.0, 2000.0, 331.0)), p);
    (a + b) * k |> outlet
}, "gboRef") await;

check("define gbk (voiced, with a bank)", defGraph("gbk", fn() Void {
    let n = node("u_smpPerc") bind(sampleBank("kit"));
    n input("notes", inlet("notes"));
    n out outlet;
}));
defSynth(smpPerc(), "gbkRef") await;

check("a bank bound to a def without one is refused", !defGraph("gbad", fn() Void {
    let wave = buffer("wave");
    vread(wave, g(0.0)) bind(sampleBank("kit")) outlet;
}));

safetyLimiter(false);
begin();
if (mode == "values") {
    newNode("gbv", 100); connect(100, 0, 0, 0);
    fillBuffer(100, 0, 1, [1.0, 2.0, 3.0, 4.0]);
} else if (mode == "osc") {
    let tables = sawTables();
    newNode("gbo", 100); connect(100, 0, 0, 0);
    fillBuffer(100, 0, 1, tables);
    newNode("gboRef", 200, [Int](), ["k": -1.0]); connect(200, 0, 0, 0);
    fillBuffer(200, 0, 1, tables);
    fillBuffer(200, 1, 1, tables);
} else {
    let id = mode == "bank" ? 100 : 200;
    newNode(mode == "bank" ? "gbk" : "gbkRef", id); connect(id, 0, 0, 0);
    loadSampleBank(id, 0, [sampleZone(fixture, 0, 127, 0, 127, 60)]);
    noteOn(id, 1, [60.0, 100.0]);
}
check("the bundle is accepted", sched(0) == 0);
