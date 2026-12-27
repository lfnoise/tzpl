-- live_init_nrt.x -- an init-only value is heard: a proxy whose source
-- outputs its init-only input "lvl" (a DC level) is defined with lvl 0.25
-- stored, played, then set to 0.5 while it runs, which crossfades to a new
-- node made with the new value. run_live_test.sh reads the level before
-- and after the change.
--
-- As in live_graph_nrt.x, the session is a clock coroutine.

import synthdef.*;
import common_ugens.*;
import live.*;
import audio_engine.*;
import clock.*;

safetyLimiter(false);

let p = ndef(1);

coro fn session() Float {
    fadeTime(0.1);
    p set("lvl", 0.25);
    define(p, fn() S { initControl("lvl", lspec(0.0, 1.0, 0.1)) * 1.0 });
    play(p);
    yield 1.0;

    p set("lvl", 0.5);
    yield 1.0;
}

go(session());
