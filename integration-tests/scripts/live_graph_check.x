-- live_graph_check.x -- live.proxy with graph def sources, no audio:
-- `p <- fn() G {...}` (graphugens, no compile) and `p <- "name"` (a def
-- already registered). The engine is never started, so each bundle runs
-- inline against the real silo graph and a bad wiring fails here.

import std.test.*;
import std.result.*;
import synthdef.*;
import common_ugens.*;
import graphugens.*;
import audio_engine.*;
import live.proxy.*;

fn okOr(r Result<String, String>, label String) Bool {
    match (r) {
        ok(m): return assertTrue(true, label);
        err(e): return assertTrue(false, label $ " -- " $ e);
    }
    false
}

fn errs(r Result<String, String>, label String) Bool {
    match (r) {
        ok(m): return assertTrue(false, label $ " -- succeeded: " $ m);
        err(e): return assertTrue(true, label);
    }
    false
}

-- a G source: registered as the proxy's graph def, a source node made
let drone = ndef(2);
okOr(define(drone, fn() G {
    let f = controlExp("freq", 40.0, 800.0, 110.0);
    sinosc([1.0, 1.003] * f) * 0.2
}) await, "G define swaps in");
let src1 = (*drone.state).src;
assertTrue((*drone.state).anchor != 0 && src1 != 0, "G define made anchor and source");
assertTrue(hasSynthDef(pxGraphDefName(0, drone.serial)), "graph def registered under the proxy's name");
assertEq((*drone.state).ctlNames, ["freq"], "control from the graph def's inputs");

-- set reaches it, and is re-applied on the next define
drone set("freq", 165.0);
assertNear(get((*drone.state).params, "freq", 0.0), 165.0, 0.0001, "param stored");

-- a dependent reading drone through `drone g`
let fx = ndef(2);
okOr(define(fx, fn() G { drone g rlpf(800.0, 0.3) * 0.5 }) await,
     "G dependent with a proxy reference wires up");
let reads = (*fx.state).reads;
assertEq(reads length, 1, "one reference recorded");
assertEq(reads[0].0, drone.serial, "the reference is to drone");
assertEq(defInputs(pxGraphDefName(0, fx.serial))[reads[0].1].name, "pxref0",
         "the reference's port is the pxref inlet");
assertEq((*fx.state).ctlNames length, 0, "a reference is not a control");

-- redefining the source under a live dependent: a fresh node, same def name
okOr(define(drone, fn() G {
    let f = controlExp("freq", 40.0, 800.0, 110.0);
    lfsaw(f) * 0.1
}) await, "G redefine under a dependent");
let src2 = (*drone.state).src;
assertTrue(src2 != 0 && src2 != src1, "redefine made a fresh source node");

-- G -> S -> G on one proxy
okOr(define(drone, fn() S { sinosc(220.0) * 0.1 }) await, "G to S");
assertEq((*drone.state).ctlNames length, 0, "S source has no controls");
okOr(define(drone, fn() G {
    controlExp("freq", 40.0, 800.0, 110.0) sinosc * 0.1
}) await, "S to G");
assertEq((*drone.state).ctlNames, ["freq"], "G again: freq is back");

-- a registered def by name: here a library def
let lib = ndef(1);
okOr(define(lib, "u_sinosc") await, "a library def by name");
assertTrue((*lib.state).src != 0, "named source made");
assertEq((*lib.state).ctlNames length > 0, true, "the library def's controls found");

-- and a defGraph by name
assertTrue(defGraph("liveTrem", fn() Void {
    sinosc(controlExp("rate", 0.1, 20.0, 4.0)) * 0.1 |> outlet;
}), "defGraph liveTrem");
okOr(define(lib, "liveTrem") await, "a defGraph by name");
assertEq((*lib.state).ctlNames, ["rate"], "its control");
lib <- ["rate": 6.0];
assertNear(get((*lib.state).params, "rate", 0.0), 6.0, 0.0001, "<- map on a named source");

-- refusals leave the running source alone
let keep = (*lib.state).src;
errs(define(lib, "noSuchDef") await, "an unknown name is refused");
errs(define(lib, fn() G { g(1.0) }) await, "a graph whose outlet is a constant is refused");
assertEq((*lib.state).src, keep, "the source is unchanged after refusals");

-- `<-` sugar compiles for every source kind
drone <- fn() G { sinosc(g(330.0)) * 0.1 };
lib <- "liveTrem";

if (testSummary() == 0) { "LIVE GRAPH ALL PASS" println; }
