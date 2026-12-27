-- live_init_check.x -- live.proxy and init-only inputs, no audio. A stored
-- value for an init-only input (initControl, a library def's delay time)
-- goes to newNode when the source node is made; setting one to a new value
-- while the source runs makes a new node of the same def with it. The
-- engine is never started, so each bundle runs inline against the real
-- silo graph: a setInput on an init-only input would refuse the swap here.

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

fn level() S = initControl("lvl", lspec(0.0, 1.0, 0.1));

-- an S source with an init-only input and a control, the init-only value
-- stored before the first define
let p = ndef(1);
p set("lvl", 0.25);
okOr(define(p, fn() S { level() * control("amp", lspec(0.0, 1.0, 1.0)) }) await,
     "S source with a stored init-only value swaps in");
let s1 = (*p.state).src;
assertTrue(s1 != 0, "source made");
assertEq((*p.state).initNames, ["lvl"], "the init-only input is recorded");
assertEq((*p.state).ctlNames, ["amp"], "and is not a control");

-- a control is set on the running node; the source stays
p set("amp", 0.5);
assertEq((*p.state).src, s1, "setting a control keeps the source");

-- the same init-only value again: nothing to do
p set("lvl", 0.25);
assertEq((*p.state).src, s1, "an unchanged init-only value keeps the source");

-- a new init-only value: a new node of the same def
p set("lvl", 0.5);
let s2 = (*p.state).src;
assertTrue(s2 != 0 && s2 != s1, "a new init-only value makes the source anew");
assertNear(get((*p.state).params, "lvl", 0.0), 0.5, 0.0001, "the value is stored");

-- the map form: a control alone keeps the source, an init-only value remakes it
p <- ["amp": 0.25];
assertEq((*p.state).src, s2, "<- with only a control keeps the source");
p <- ["amp": 0.75, "lvl": 0.125];
let s3 = (*p.state).src;
assertTrue(s3 != s2, "<- with a new init-only value makes the source anew");

-- a redefine takes the stored init-only value too
okOr(define(p, fn() S { level() * 0.5 }) await, "redefine with the stored init-only value");
assertEq((*p.state).initNames, ["lvl"], "still init-only after the redefine");
assertEq((*p.state).ctlNames length, 0, "amp is gone from the new source");

-- a G source: a control feeding a library def's init-only delay time is an
-- init-only inlet of the graph def
let gp = ndef(1);
gp set("dt", 0.02);
okOr(define(gp, fn() G {
    combn(dust(g(20.0)), control("dt", 0.001, 0.1, 0.01), g(1.0)) * 0.1
}) await, "G source with an init-only inlet swaps in");
assertEq((*gp.state).initNames, ["dt"], "the inlet feeding an init-only input is init-only");
let g1 = (*gp.state).src;
gp set("dt", 0.03);
assertTrue((*gp.state).src != g1, "a new value remakes the G source (no rebuild)");

-- a library def by name: its init-only inputs come from defInputs
let lp = ndef(1);
okOr(define(lp, "u_combn") await, "u_combn by name");
var initIns = [String]();
for (d : defInputs("u_combn")) { if (d.initOnly) { initIns push!(d.name); } }
assertTrue(initIns length > 0, "u_combn has an init-only input");
assertEq((*lp.state).initNames, initIns, "the named source's init-only inputs");
let l1 = (*lp.state).src;
lp set(initIns[0], 0.05);
assertTrue((*lp.state).src != l1, "a new value remakes the named source");

-- silenced: the value is stored, and there is nothing to remake
p silence;
p set("lvl", 0.9);
assertEq((*p.state).src, 0, "a silent proxy stays silent");
assertNear(get((*p.state).params, "lvl", 0.0), 0.9, 0.0001, "the value is stored for later");

if (testSummary() == 0) { "LIVE INIT ALL PASS" println; }
