-- live_freeall_check.x -- live.proxy after "free all nodes", no audio.
-- freeAllNodes (the app's panic button sends the same bundle) frees the
-- proxies' nodes under the module. The module must notice: the proxies go
-- silent with their ids forgotten, a redefine builds afresh (no "swap
-- bundle rejected"), and play makes a lost source anew together with the
-- sources it reads. The engine is never started, so each bundle runs
-- inline against the real silo graph and a stale id fails here.

import std.test.*;
import std.result.*;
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

fn padFn() G {
    let f = controlExp("freq", 40.0, 800.0, 110.0);
    lfsaw([1.0, 1.003] * f) rlpf(f * 6.0, 0.3) * 0.2
}

let pad = ndef(2);
okOr(define(pad, padFn) await, "pad defined");
pad set("freq", 147.0);
let echo = ndef(2);
okOr(define(echo, fn() G { pad g combn(0.25, 3.0) * 0.4 }) await, "echo reads pad");
assertEq(play(echo) await, 0, "echo plays");
let quiet = ndef(2);
okOr(define(quiet, padFn) await, "a third proxy");
quiet silence;
assertTrue((*quiet.state).src == 0, "silenced on purpose");

-- free all nodes, as the panic button does
let before = freeAllCount(0);
begin(); freeAllNodes(); assertEq(go(0), 0, "free all nodes");
assertEq(freeAllCount(0), before + 1, "the silo counted it");

-- the module notices at its next call
dump() println;
let ps = *pad.state;
let es = *echo.state;
assertTrue(ps.anchor == 0 && ps.src == 0 && ps.monitor == 0, "pad's ids are forgotten");
assertTrue(es.anchor == 0 && es.src == 0 && es.monitor == 0 && !es.playing, "echo's too, and it is not playing");
assertTrue(ps.lost && es.lost, "both had a source: marked lost");
assertTrue(!(*quiet.state).lost, "a silenced proxy is not lost");
assertNear(get(ps.params, "freq", 0.0), 147.0, 0.0001, "stored params survive");

-- play makes echo anew, and pad with it (echo reads pad)
assertEq(play(echo) await, 0, "play after free all");
let es2 = *echo.state;
let ps2 = *pad.state;
assertTrue(es2.src != 0 && es2.anchor != 0 && es2.monitor != 0 && es2.playing, "echo rebuilt and playing");
assertTrue(!es2.lost, "echo no longer lost");
assertTrue(ps2.src != 0 && ps2.anchor != 0 && !ps2.lost, "pad's source made anew for its reader");
assertTrue((*quiet.state).src == 0, "the silenced proxy stays silent");

-- a redefine and a set go through (stale ids would be rejected)
okOr(define(pad, fn() G { sinosc([1.0, 1.003] * 220.0) * 0.1 }) await, "redefine after free all");
pad set("freq", 165.0);

-- twice more: free all, then redefine straight away (no play first)
begin(); freeAllNodes(); go(0);
okOr(define(pad, padFn) await, "redefine right after a second free all");
assertTrue((*pad.state).src != 0 && (*pad.state).anchor != 0, "pad built afresh");
assertTrue(!(*pad.state).playing, "free all stopped it: not playing until play");
begin(); freeAllNodes(); go(0);
okOr(define(echo, fn() G { pad g combn(0.2, 2.0) * 0.4 }) await, "a reader redefined after free all");
assertTrue((*pad.state).src != 0 && !(*pad.state).lost, "brings back the lost proxy it reads");

clearAll();
let failed = testSummary();
println(failed == 0 ? "LIVE FREEALL ALL PASS" : "LIVE FREEALL FAIL");
