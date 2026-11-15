-- Run-time voice counts (synthc/compile.x defSynthVoices): the voice count
-- of a voiced def is given when a node is made, newNode(def, id, [voices]).
--
-- Prints PASS/FAIL lines for the definition and introspection checks, then
-- sets up an NRT render that run_dyn_voices_test.sh measures. Each voice of
-- "dcv" puts out its note's `val` while its gate is on, and the def sums
-- them, so a node's DC is (sounding voices) x val. Six notes go to each of
-- three nodes:
--     4 voices (the default), val 0.001  ->  0.004   (two notes stolen)
--     16 voices,              val 0.01   ->  0.06    (more than the graph says)
--     3 voices,               val 0.1    ->  0.3     (a count that is padded)
-- and to an AoS def (control flow in the voice) with 5 voices, val 1.0 -> 5,
-- and a def with two channels a voice (val, val / 2) with 6 voices, val 10
-- -> 60 left, 30 right.
-- "vout" does not sum its voices: an output channel per voice. A node of 3
-- voices holds notes of 0.0001, 0.0002 and 0.0003; "total3" sums its three
-- channels  ->  0.0006.
import audio_engine.*;
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import std.result.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

fn val() S = noteParam("val", ControlSpec { lo: 0.0, hi: 10.0, init: 0.0, warp: ControlWarp.linear });

-- silence 0: no voice is ever skipped, so the padding voices run too
fn dcv() S { voicer(4, fn() S { val() * gate() }, 0.0) sum |> outlet }
-- the same with idle voices skipped, two channels a voice
fn dcv2() S { voicer(4, fn() S { let v = val(); [v, v * 0.5] stack * gate() }) sum(0) |> outlet }
-- control flow in the voice body: per-voice structs
fn dcvAoS() S { voicer(4, fn() S { let g = gate(); (g > 0) pause(fn() S { val() * g }) }) sum |> outlet }
-- puts a condition on the count: the voices in pairs, so an even count
fn pairs() S { voicer(4, fn() S { val() * gate() }) reshape([-1, 2]) sum(0) |> outlet }
-- the count written as an argument in the graph, beside another: plain
-- defSynth, voices by channels
fn poly() S {
    let c = arg("chans", 2);
    voicer(arg("voices", 3), fn() S { val() * gate() * control("level", lspec(0.0, 1.0, 1.0), c) }) sum(0) |> outlet
}

-- the voices not summed: a channel a voice
fn vout() S { voicer(4, fn() S { val() * gate() }, 0.0) |> outlet }
fn total3() S { inlet(FLOAT32, 3, "in") sum |> outlet }

check("define dcv", defSynthVoicesChecked(dcv, "dcv") await isOk);
check("define dcv2", defSynthVoicesChecked(dcv2, "dcv2") await isOk);
check("define dcvAoS", defSynthVoicesChecked(dcvAoS, "dcvAoS") await isOk);
check("define vout", defSynthVoicesChecked(vout, "vout") await isOk);
defSynth(total3, "total3") await;
check("define pairs", defSynthVoicesChecked(pairs, "pairs") await isOk);
check("a graph that pairs its voices takes an even count only",
      defOutputs("pairs")[0].shape == [2] && defOutputs("pairs", [6])[0].shape == [2]
      && defInputs("pairs", [6])[0].shape == [6, 2] && defOutputs("pairs", [3]) isEmpty);
check("define poly (defSynth, arg in the graph)", defSynthChecked(poly, "poly") await isOk);
check("poly takes chans and voices",
      defArgs("poly") length == 2 && defArgs("poly")[0].name == "chans" && defArgs("poly")[1].name == "voices"
      && defOutputs("poly", [5, 7])[0].shape == [5]
      && defInputs("poly", [5, 7]) filter(fn(p DefPort) Bool { p.name == "notes" }) map(fn(p DefPort) [Int] { p.shape }) == [[7, 2]]);

let args = defArgs("dcv");
check("dcv takes voices, default 4", args length == 1 && args[0].name == "voices" && args[0].init == 4);
check("notes has a row per voice", defInputs("dcv")[0].shape == [4, 2]
      && defInputs("dcv", [16])[0].shape == [16, 2] && defInputs("dcv", [3])[0].shape == [3, 2]);
check("the output does not change", defOutputs("dcv", [16])[0].shape isEmpty && defOutputs("dcv2", [16])[0].shape == [2]);
check("a voicer straight to an outlet has a channel a voice",
      defOutputs("vout")[0].shape == [4] && defOutputs("vout", [3])[0].shape == [3] && defInputs("vout", [3])[0].shape == [3, 2]);
check("too many voices are refused", defInputs("dcv", [40000]) isEmpty);

safetyLimiter(false);
begin();
newNode("dcv", 100);
newNode("dcv", 101, [16]);
newNode("dcv", 102, ["voices": 3]);
newNode("dcvAoS", 103, [5]);
newNode("dcv2", 104, [6]);
for (n : [100, 101, 102, 103]) { connect(n, 0, 0, 0); }
connect(104, 0, 0, 0);
newNode("vout", 105, [3]); newNode("total3", 106);
connect(105, 0, 106, 0); connect(106, 0, 0, 0);
check("the bundle is accepted", sched(0) == 0);

begin();
for (k : (1..6)) {
    noteOn(100, k, [0.001]);
    noteOn(101, k, [0.01]);
    noteOn(102, k, [0.1]);
    noteOn(103, k, [1.0]);
    noteOn(104, k, [10.0]);
}
for (k : (1..3)) { noteOn(105, k, [0.0001 * k]); }
check("the notes are accepted", sched(0) == 0);

println("-- the next bundle is refused --");
begin();
newNode("dcv", 110, [0]);
check("no voices is refused", sched(0) != 0);
