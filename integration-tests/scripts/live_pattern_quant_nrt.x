-- live_pattern_quant_nrt.x -- pattern players start and switch on the
-- quant grid (issue #22). The voice outputs 0.001 * freq while its gate is
-- open, so each sequence is a level: A 0.1, B 0.3, C 0.2.
--
--   beat 2.3  play A with quant 1        -> A starts at beat 3
--   beat 4.3  replace with B, quant 1    -> B from beat 5; A released there
--   beat 6.5  quant(2) for the silo, then replace with C, no quant given
--             -> C from beat 8 (the silo's setting)
--
-- The proxy is defined and playing (with no fade) two beats before the
-- first pattern, so its source is up before any note is due.
--
-- A is one note 3.6 beats long, so it still sounds at the switch to B: it
-- must be released on that beat (the level goes 0.1 -> 0.3, not 0.4). B
-- and C play a 0.75 beat note on every beat. run_live_test.sh reads the
-- levels (rendered with 64-sample buffers: an onset is exact when its
-- beat starts an engine block).
-- The session is a clock coroutine, as in live_graph_nrt.x.

import synthdef.*;
import common_ugens.*;
import live.*;
import audio_engine.*;
import music.pat.*;
import clock.*;

safetyLimiter(false);
setTempo(120.0);

let k = ndef(1);

fn notes(f Float, dur Float, legato Float) List<Event> =
    bind(List(f) cyc hz, List(dur) cyc, List(0.5) cyc, List(legato) cyc);

coro fn session() Float {
    define(k, fn() S {
        voicer(4, fn() S { noteParam("freq", lspec(0.0, 1000.0, 0.0)) * 0.001 * gate() }) sum
    });
    fadeTime(0.0);
    play(k);
    yield 2.3;
    let pl = play(k, notes(100.0, 4.0, 0.9), et12, major, 4, 0, 1.0);
    yield 2.0;
    pl replace(notes(300.0, 1.0, 0.75), 1.0);
    yield 2.2;
    quant(2.0);
    pl replace(notes(200.0, 1.0, 0.75));
    yield 3.0;
    pl stop;
}

go(session());
