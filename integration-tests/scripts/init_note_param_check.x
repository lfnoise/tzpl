-- Init-only note parameters (synthdef's initNoteParam): read once, when a
-- voice starts a note, from the value noteOn gives (else the spec's init),
-- and fixed for that note. The plugin describes its note parameters
-- ("loadNoteParamDefs"), so the engine refuses a noteSetParams that changes
-- an init-only one (errInitOnlyInput), on the def's nodes and through a
-- voiced graph def.
--
-- Prints PASS/FAIL lines, then sets up an NRT render (96 kHz) that
-- run_init_only_test.sh measures. inp's voices each output
-- (ph * 2 + lvl) * gate, summed:
--   at 0      note 1, ph 0.25, lvl 0.5            0.5 + 0.5      = 1.0
--   at 0.01   noteSetParams lvl 0.125             0.5 + 0.125    = 0.625
--   at 0.02   noteSetParams ph 0.4: refused       (unchanged)    = 0.625
--   at 0.03   note 2, ph 0.0625, lvl 0            + 0.125        = 0.75
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.result.*;
import graphdef as gd;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

check("define inp", defSynthChecked(fn() S {
    voicer(4, fn() S {
        let ph = initNoteParam("ph", lspec(0.0, 1.0, 0.0));
        let lvl = noteParam("lvl", lspec(0.0, 1.0, 0.5));
        (ph * 2.0 + lvl) * gate()
    }) sum |> outlet
}, "inp") await isOk);

let nps = defNoteParams("inp");
check("three note parameters, the gate first",
    nps length == 3 && nps[0].name == "gate" && nps[0].column == 0);
check("ph is init-only, column 1", nps[1].name == "ph" && nps[1].initOnly && nps[1].column == 1);
check("lvl is not, column 2, spec init 0.5",
    nps[2].name == "lvl" && !nps[2].initOnly && nps[2].column == 2 && nps[2].init == 0.5);
check("an unvoiced def has none", defNoteParams("u_sinosc") isEmpty);

-- a voiced graph def passes its inner def's note parameters on
check("define inpG", gd.defGraph("inpG", fn() Void {
    gd.ugen("inp", ["notes": gd.inlet("notes")]) gd.outlet;
}));
let gnps = defNoteParams("inpG");
check("the graph def has inp's note parameters", gnps length == 3 && gnps[1].initOnly);

safetyLimiter(false);
begin();
newNode("inp", 300);
connect(300, 0, 0, 0);
newNode("inpG", 301);
check("the nodes are made", sched(0) == 0);
begin();
noteOn(300, 1, [0.25, 0.5]);
noteOn(301, 1, [0.25, 0.5]);
check("noteOn gives the init-only value", sched(0) == 0);
begin();
noteSetParams(300, 1, 1, [0.125]);
check("noteSetParams on lvl is accepted", sched(0, 0, 0.01) == 0);

println("-- the next bundles are refused --");
begin();
noteSetParams(300, 1, 0, [0.4]);
check("noteSetParams on the init-only ph is refused", sched(0, 0, 0.02) != 0);
begin();
noteSetParams(300, 1, 1, [0.0]);
noteSetParams(300, 1, 0, [0.4, 0.0]);
check("a range over ph is refused, lvl's change with it", sched(0, 0, 0.02) != 0);
begin();
noteSetParams(301, 1, 0, [0.4]);
check("through the graph def as well", sched(0, 0, 0.02) != 0);
println("-- end of refusals --");

begin();
noteOn(300, 2, [0.0625, 0.0]);
check("a second note with its own value", sched(0, 0, 0.03) == 0);
