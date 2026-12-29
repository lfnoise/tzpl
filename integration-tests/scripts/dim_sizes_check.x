-- Specialised bodies of a def with instantiation arguments
-- (devplans/DYNAMIC_DIMS_DESIGN.md, step 5): defSynth(fn, name, sizes)
-- builds the general body and, for each listed tuple of sizes, the same
-- graph function with those numbers written in. newNode takes the body for
-- its arguments if there is one, else the general body.
--
-- Prints PASS/FAIL lines, then sets up an NRT render that
-- run_dim_sizes_test.sh measures: gainS at 1 (its body for 1), at its
-- default 2 (its body for 2) and at 5 (the general body); mixS at 3 (its body
-- for 3; it has control flow); gainT at its default (the general body, the
-- default not being listed). DC 0.266 left, 0.576 right.
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;
import std.result.*;
fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }
fn gainN() S {
    let n = arg("chans", 2);
    control("in", lspec(-1.0, 1.0, 0.0), n) * control("gain", lspec(0.0, 4.0, 1.0)) |> outlet
}
let r = defSynthChecked(gainN, "gainS", [[1], [2]]) await;
match (r) { ok(cpp): {
    check("gainS has bodies for 1 and 2 and a general one", cpp contains("variant 0: gainS(1)") && cpp contains("variant 1: gainS(2)") && cpp contains("the general body"));
} err(m): { println("FAIL define gainS: " $ m); } }
check("gainS 5 wide for [5]", defOutputs("gainS", [5])[0].shape == [5]);
check("gainS 1 wide for [1]", defOutputs("gainS", [1])[0].shape == [1]);
-- default not listed: the general body at the default
let r3 = defSynthChecked(gainN, "gainT", [[4]]) await;
match (r3) { ok(cpp): { check("gainT: the default is the general body", cpp contains("tzplv_gainT_g::load()")); } err(m): { println("FAIL define gainT: " $ m); } }
check("gainT default ports 2 wide", defOutputs("gainT")[0].shape == [2]);
-- control flow over a symbolic width
fn mixN() S {
    let x = control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 2));
    if_(control("on", lspec(0.0, 1.0, 1.0)) > 0.5, fn() S { x }, fn() S { x * 0.5 }) sum outlet
}
-- and one the general body does not compile (debug)
fn printed() S { control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 4)) debug("in") outlet }
let r5 = defSynthChecked(printed, "debugS", [[6]]) await;
match (r5) { ok(cpp): { check("debugS built for 6 and its default", cpp contains("variant 0: debugS(6)") && cpp contains("variant 1: debugS(4)") && !(cpp contains("the general body"))); }
             err(m): { println("FAIL define debugS: " $ m); } }
check("debugS is 6 wide for [6], and has no size 5", defOutputs("debugS", [6])[0].shape == [6] && defOutputs("debugS", [5]) isEmpty);
-- sizes derived from the argument that are not polynomials in it: a quotient
-- rounded up, and a least common multiple
fn everyOther() S { control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 4)) stride(2) outlet }
let r6 = defSynthChecked(everyOther, "strideS", [[6]]) await;
match (r6) { ok(cpp): { check("strideS built for 6 and the general body", cpp contains("variant 0: strideS(6)") && cpp contains("the general body")); }
             err(m): { println("FAIL define strideS: " $ m); } }
check("strideS is 3, 3, 2 and 1 wide for 6, 5, 4 and 1", defOutputs("strideS", [6])[0].shape == [3] && defOutputs("strideS", [5])[0].shape == [3]
      && defOutputs("strideS")[0].shape == [2] && defOutputs("strideS", [1])[0].shape == [1]);
fn threes() S { control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 2)) * [1.0, 2.0, 3.0] vec |> outlet }
check("define lcmS", defSynthChecked(threes, "lcmS", [[3]]) await isOk);
check("lcmS is 3, 6 and 12 wide for 3, 2 and 4", defOutputs("lcmS", [3])[0].shape == [3] && defOutputs("lcmS")[0].shape == [6] && defOutputs("lcmS", [4])[0].shape == [12]);
let r2 = mixN defSynth("mixS", [[3]]) await;
check("mixS built for 3 and the general body", r2 contains("variant 0: mixS(3)") && r2 contains("the general body"));
check("bad tuple length is an error", defSynthChecked(gainN, "gainU", [[1, 2]]) await isErr);
fn evenN() S { control("in", lspec(-1.0, 1.0, 0.0), arg("chans", 2) multipleOf(2)) * [1.0, 2.0] vec |> outlet }
let r4 = defSynthChecked(evenN, "evenS", [[3]]) await;
match (r4) { ok(_): { println("FAIL evenS at 3 should not build"); } err(m): { println("PASS evenS at 3 refused: " $ m); } }
safetyLimiter(false);
begin();
newNode("gainS", 100, [1]); setInput(100, "in", 0.05); connect(100, 0, 0, 0);
newNode("gainS", 101);      setInput(101, "in", [0.05, 0.15]); setInput(101, "gain", 2.0); connect(101, 0, 0, 0);
newNode("gainS", 102, [5]); setInput(102, "in", [0.01, 0.02, 0.0, 0.0, 0.0]); connect(102, 0, 0, 0);
newNode("mixS", 103, [3]);  setInput(103, "in", [0.001, 0.002, 0.003]); connect(103, 0, 0, 0);
newNode("gainT", 104);      setInput(104, "in", [0.1, 0.2]); connect(104, 0, 0, 0);
check("the bundle is accepted", sched(0) == 0);
begin();
newNode("debugS", 110, [5]);
check("debugS refuses 5", sched(0) != 0);
