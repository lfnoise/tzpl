-- live_graph_nrt.x -- one proxy session rendered offline with synthdef
-- sources (TZPL_LG_MODE=s) or with graph def sources (TZPL_LG_MODE=g):
-- define and play, set a control, add a dependent that reads the first
-- proxy, crossfade-redefine the first under it, fade out. The two renders
-- must null (run_live_test.sh compares them): graphugens and common_ugens
-- compute the same signals, and the proxy choreography is the same.
--
-- As in live_nrt_render.x, the session is a clock coroutine (an NRT script
-- must not wait on time at its top level) and defines complete inline.

import std.result.*;
import synthdef.*;
import common_ugens.*;
import filters.*;
import graphugens.*;
import live.*;
import audio_engine.*;
import clock.*;

let useG = match (getEnv("TZPL_LG_MODE")) { Option.some(s): s == "g"; Option.none: false; };

safetyLimiter(false);

let drone = ndef(2);
let fx = ndef(2);

fn defineDrone(saw Bool) Void {
    if (useG) {
        define(drone, fn() G {
            let f = controlExp("freq", 40.0, 800.0, 110.0);
            saw ? lfsaw([1.0, 1.003] * f) * 0.1 : sinosc([1.0, 1.003] * f) * 0.2
        });
    } else {
        define(drone, fn() S {
            let f = control("freq", espec(40.0, 800.0, 110.0));
            saw ? lfsaw([1.0, 1.003] * f) * 0.1 : sinosc([1.0, 1.003] * f) * 0.2
        });
    }
}

coro fn session() Float {
    fadeTime(0.25);
    defineDrone(false);
    play(drone);
    yield 0.5;

    drone set("freq", 330.0);
    yield 0.25;

    if (useG) {
        define(fx, fn() G { drone g rlpf(900.0, 0.4) * 0.5 });
    } else {
        define(fx, fn() S { drone() rlpf(900.0, 0.4) * 0.5 });
    }
    play(fx);
    yield 0.5;

    -- the dependent keeps reading drone through the crossfade
    defineDrone(true);
    yield 0.75;

    endAll(0.25);
    yield 0.5;
}

go(session());
