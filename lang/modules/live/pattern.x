-- live/pattern.x -- pattern proxies: play Event streams into a live proxy.
--
-- A proxy whose definition uses voicer + noteParam is a note target. The
-- Voice is derived automatically from the proxy's scanned noteParams
-- (names in declaration order, defaults from each spec's init; gate is
-- engine-managed and excluded), so
--
--     import live.*;
--     import music.pat.*;
--
--     let keys = ndef(2);
--     keys <- fn() S {
--         voicer(16, fn() S {
--             let f = noteParam("freq", espec(20.0, 2000.0, 440.0));
--             let a = noteParam("amp", lspec(0.0, 1.0, 0.5));
--             sinosc(f) * a * (gate() adsr(0.01, 0.1, 0.7, 0.3))
--         }) sum
--     };
--     keys play;
--     let pl = play(keys, bind(...events...));
--     ...
--     pl stop;
--
-- The target node is re-resolved from the proxy at every emission, so a
-- mid-pattern redefine retargets seamlessly: notes ringing on the old
-- source fade out with the crossfade while new noteOns land on the new
-- source. The Voice is derived when the proxy's definition is there: a
-- play() issued while the first definition is still compiling (the cell
-- above, run as one) parks its events and scores them the moment the
-- noteParams are known, so the sequence starts as soon as the sound
-- exists instead of playing every note at the spec defaults. (The Voice's
-- param names are latched once derived; a redefine that renames
-- noteParams needs a fresh play().)
--
-- Quantization: `play(px, events, ..., quant)` starts, and
-- `replace(pl, events, quant)` switches, at the next beat on a grid of
-- `quant` beats, counted from beat 0 of the scheduler's clock (the grid
-- music.play uses, so live and music.play patterns line up). The old
-- sequence plays up to that beat and its notes are released there. Left
-- out, `quant` is the silo's `quant()` setting; 0 is now.
--
-- Requires the audio engine bridge (tzpl_app); not loadable under plain tzpl.

export music.score.*;

import bundles.*;
import audio_engine.*;
import clock.*;
import live.proxy.*;

-- Commands closer together than this are simultaneous and share a Bundle.
const _kGroupEps = 0.000000001;

-- Slack when rounding up to the grid: a call made at (or a hair after) a
-- grid beat takes that beat, not the next one.
const _kQuantEps = 0.000001;

-- A cutoff that is never reached: the stream has not been replaced.
const _kNever = 1000000000000.0;

---------------------------------------------------------------------------
-- Player handle

-- One sequence the player started (play / replace), with the queue after
-- it while it is the current one. A replace sets the cutoff of the streams
-- it supersedes to its start beat.
struct PxStream {
    cutoff Ref<Float>,               -- scheduler beat it stops at
    idBase Ref<Int>,                 -- its noteID range (poly ids)
    done Ref<Bool>,
}

struct PxPlayerState {
    queue [List<Event>],             -- sequences to play after the current
    live [PxStream],                 -- streams started and not yet done
    stopped Bool,
}

struct PxPlayer {
    state Ref<PxPlayerState>,
    px Proxy,
    voice Ref<Voice>,                -- names empty until the definition landed
    poly Int,
    tuning Tuning,
    scale Scale,
    clock Int,
}

fn _voiceOf(px Proxy, poly Int) Voice {
    let ps = *px.state;
    voice(0, ps.noteNames, ps.noteDefaults, poly)
}

fn _hasVoice(pl PxPlayer) Bool = (*pl.voice).names length > 0;

-- Derive the Voice once the proxy's definition has note parameters.
fn _ensureVoice(pl PxPlayer) Bool {
    if (pl _hasVoice) { return true; }
    if ((*pl.px.state).noteNames isEmpty) { return false; }
    pl.voice <- _voiceOf(pl.px, pl.poly);
    true
}

-- Disjoint noteID ranges per stream: a collision lets one stream's noteOff
-- release the other stream's voice, and the missed release sticks a note.
let _nextNoteIdBase = &0;
fn _takeNoteIdBase(poly Int) Int {
    let base = *_nextNoteIdBase;
    _nextNoteIdBase <- base + poly;
    base
}

-- Rebuild a scored command against the proxy's CURRENT source node.
fn _cmdOnNode(c NoteCmd, node Int) EngineCmd {
    match (c) {
        noteOn(n, id, ps): EngineCmd.noteOn(node, id, ps);
        noteOff(n, id): EngineCmd.noteOff(node, id);
        noteSetParams(n, id, first, ps, ramp): EngineCmd.noteSetParams(node, id, first, ps, ramp);
    }
}

-- Beats between checks while a play() waits for its proxy to finish
-- compiling (tens of milliseconds at any usual tempo).
const _kBuildPoll = 0.05;

-- The first beat at or after now on a grid of `q` beats (counted from beat
-- 0 of the scheduler's clock); q <= 0 is now.
fn _gridBeat(q Float) Float {
    let now = getBeats();
    if (q <= 0.0) { return now; }
    let b = ceil(now / q - _kQuantEps) * q;
    b < now ? now : b
}

-- A quant argument left out (< 0) is the silo's quant() setting.
fn _quantFor(px Proxy, q Float) Float = q < 0.0 ? getQuant(px.silo) : q;

-- Plays one stream: its score's beat 0 at scheduler beat `start` (or, when
-- the proxy's definition is still compiling then, at the first grid beat
-- once it is there), then the queue while it is the current stream. Every
-- bundle goes out at origin + t + latency, and the node is the proxy's
-- source as it is at that onset.
coro fn _streamCo(pl PxPlayer, events List<Event>, start Float, q Float, me PxStream) Float {
    let st = pl.state;
    let px = pl.px;
    let now0 = getBeats();
    if (start > now0 + _kGroupEps) { yield start - now0; }
    var origin = start;
    var ready = false;
    var waiting = true;
    while (waiting) {
        if ((*st).stopped || *me.cutoff < _kNever) {
            waiting = false;
        } else if (pl _ensureVoice) {
            ready = true;
            waiting = false;
        } else if ((*px.state).building) {
            yield _kBuildPoll;          -- definition still compiling
        } else {
            println("live: proxy has no note parameters -- define it with a voicer (or a voiced def that describes its note parameters) before playing events into it");
            waiting = false;
        }
    }
    if (ready && getBeats() > origin + _kGroupEps) {
        -- the definition landed after the start beat: the next grid beat
        origin = _gridBeat(q);
        let now1 = getBeats();
        if (origin > now1 + _kGroupEps) { yield origin - now1; }
    }
    var cur List<(Float, NoteCmd)> = nil;
    if (ready) { cur = score(events, *pl.voice, pl.tuning, pl.scale, *me.idBase); }
    var at = 0.0;
    while (ready) {
        let s = *st;
        if (s.stopped) { break; }
        let cut = *me.cutoff;
        if (cur isNil) {
            -- a superseded stream leaves the queue to the one replacing it
            if (cut < _kNever || s.queue isEmpty) { break; }
            let es = s.queue[0];
            let rest = s.queue drop(1);
            s.queue clear! append!(rest);
            let base = _takeNoteIdBase(pl.poly);
            me.idBase <- base;
            origin = origin + at;
            at = 0.0;
            cur = score(es, *pl.voice, pl.tuning, pl.scale, base);
        } else {
            let t0 = (cur head).0;
            if (origin + t0 >= cut - _kGroupEps) { break; }   -- replaced from here on
            if (t0 > at + _kGroupEps) {
                yield t0 - at;          -- sleep until the group is due
                at = t0;
            } else {
                -- one Bundle per onset group, aimed at the proxy's source
                -- as it is NOW; a silent proxy (src 0) skips the group.
                let node = (*px.state).src;
                var b = bundle();
                while (cur notNil && (cur head).0 <= t0 + _kGroupEps) {
                    b = b add((cur head).1 _cmdOnNode(node));
                    cur = cur tail;
                }
                if (node != 0 && b length > 0) {
                    b sched(px.silo, pl.clock, origin + t0 + getLatency());
                }
            }
        }
    }
    me.done <- true;
}

-- Start a stream of `events` at scheduler beat `start`, superseding every
-- stream the player has running from that beat on: each stops there, and
-- its notes are released there (its own noteID range only, so the new
-- stream's notes starting on that beat are not touched).
fn _startStream(pl PxPlayer, events List<Event>, start Float, q Float) Void {
    let s = *pl.state;
    let node = (*pl.px.state).src;
    for (l : s.live) {
        if (!(*l.done) && *l.cutoff > start) {
            l.cutoff <- start;
            if (node != 0) {
                var b = bundle();
                let base = *l.idBase;
                var i = 0;
                while (i < pl.poly) {
                    b = b noteOff(node, base + i);
                    i = i + 1;
                }
                b sched(pl.px.silo, pl.clock, start + getLatency());
            }
        }
    }
    let live = s.live filter(fn(l PxStream) Bool = !(*l.done));
    s.live clear! append!(live);
    let me = PxStream { cutoff: &_kNever, idBase: &_takeNoteIdBase(pl.poly), done: &false };
    s.live push!(me);
    go(_streamCo(pl, events, start, q, me));
}

---------------------------------------------------------------------------
-- Playing events into a proxy

-- Compile events through the tuning and start playing into `px` at the
-- next beat on a grid of `quant` beats (left out: the silo's quant()
-- setting; 0: now). The Voice comes from the proxy's current definition's
-- noteParams.
fn play(px Proxy, events List<Event>, t Tuning = et12, s Scale = major,
        poly Int = 16, clock Int = 0, quant Float = -1.0) PxPlayer {
    let st = &PxPlayerState {
        queue: [List<Event>](),
        live: [PxStream](),
        stopped: false,
    };
    let pl = PxPlayer { state: st, px: px, voice: &_voiceOf(px, poly), poly: poly,
                        tuning: t, scale: s, clock: clock };
    let q = _quantFor(px, quant);
    pl _startStream(events, _gridBeat(q), q);
    pl
}

-- Stop now and release everything the proxy's source holds.
fn stop(pl PxPlayer) Void {
    pl.state <- PxPlayerState { ...(*pl.state), stopped: true };
    let node = (*pl.px.state).src;
    if (node != 0) { bundle() allNotesOff(node) go(pl.px.silo); }
}

-- Swap the playing sequence for `events` at the next beat on a grid of
-- `quant` beats (left out: the silo's quant() setting; 0: now). The old
-- sequence plays up to that beat and its notes are released there; the new
-- one starts from its beat 0 there. The queue is kept and follows the new
-- sequence. A stopped player stays stopped: play() starts a new one.
fn replace(pl PxPlayer, events List<Event>, quant Float = -1.0) Void {
    if ((*pl.state).stopped) { return; }
    let q = _quantFor(pl.px, quant);
    pl _startStream(events, _gridBeat(q), q);
}

-- Append a sequence to play after the current one ends.
fn enqueue(pl PxPlayer, events List<Event>) Void {
    (*pl.state).queue push!(events);
}
