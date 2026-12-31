-- live/proxy.x -- handle-based node proxies for live coding (JITLib-style).
--
-- A Proxy is a persistent, symbolic connection point in a silo's signal
-- graph. The user writes signal functions and refers to other proxies as
-- values; this module owns every node ID, connect/disconnect, bundle,
-- crossfade, and deferred cleanup.
--
--     import live.*;
--
--     -- create once:
--     let drone = ndef(2);
--     let verb = ndef(2);
--
--     -- redefine freely; each assignment crossfades old -> new:
--     drone <- fn() S { sinosc([220.0, 220.7]) * 0.2 };
--     verb <- fn() S { drone() reverb(3.5, 0.4, 0.5) };
--     verb play;
--
--     drone set("freq", 165.0);     -- controls, re-applied across redefines
--     verb amp(0.5);                -- monitor volume (dependents unaffected)
--     endAll(2.0);                  -- fade everything out and free it
--
-- "Free all nodes" (the app's panic button, or freeAllNodes in a script)
-- frees the proxies' nodes with everything else. The module notices at its
-- next call in that silo: the proxies go silent and stop playing, keeping
-- their definitions and stored params. `<-` builds a proxy afresh, and play
-- re-makes the source it had, with the sources of the proxies it reads.
--
-- A source can also be a graph def of precompiled ugens (import
-- graphugens), ready at once with no compile, or any registered def:
--
--     drone <- fn() G { sinosc(g([220.0, 220.7])) * 0.2 };
--     verb <- fn() G { drone g flanger(0.1, 1.0, 0.7, 1.0) * 0.6 };
--     drone <- "wobble";            -- a defGraph, library def or defSynth
--
-- Topology: each proxy owns a hidden passthrough "anchor" node. The anchor
-- inlet is the summing point (engine fan-in mixers sum multiple sources for
-- free) and the anchor outlet is the stable output dependents connect to,
-- so redefines never rewire readers. play() adds a separate monitor node
-- (anchor -> monitor -> Audio Out) whose volume inlet only affects what you
-- hear. Nodes unreachable from Audio Out cost nothing, so an unplayed,
-- unreferenced proxy is free.
--
-- Identity is the handle: re-running `let p = ndef(...)` makes a NEW proxy
-- (the old one keeps sounding until clearAll()). The live-coding pattern is
-- create-once, then redefine through `<-`.
--
-- Requires the audio engine bridge (tzpl_app); not loadable under plain tzpl.

export live.plan.*;

import synthdef.*;
import synthc.compile.*;
import std.result.*;
import bundles.*;
import audio_engine.*;
import clock.*;
import graphdef.*;

---------------------------------------------------------------------------
-- Types

-- A graph function for a graph def (graphdef / graphugens): the proxy's
-- source made from precompiled ugens, with no compile.
type GGraphFn = fn() G;

-- What a proxy is defined from.
enum PxSource {
    synth GraphFn,              -- fn() S: compiled by synthc (defSynth)
    graph GGraphFn,             -- fn() G: registered as a graph def
    named String,               -- a def already registered, by name
    again,                      -- the current source, made anew (a changed
                                -- init-only value)
}

-- A source ready to swap in: its def and what the swap needs to know.
struct PxBuilt {
    defName String,
    ctls [String],              -- inputs setInput may set by name
    inits [String],             -- init-only inputs: values go to newNode
    noteNames [Symbol],
    noteDefaults [Float],
    refs [Proxy],               -- referenced proxies, in reference order
    refPorts [(Int, Int)],      -- (input port, index into refs)
}

struct ProxyState {
    shape Shape,                -- the proxy's signal shape (its anchor's)
    anchor Int,                 -- anchor node id, 0 until created
    monitor Int,                -- monitor node id, 0 until first play
    src Int,                    -- current source node id, 0 = silent
    playing Bool,
    building Bool,              -- a compile is in flight (serializes redefines)
    pending [PxSource],         -- newest redefine queued during a build (0/1)
    params [String: Float],     -- last-set values, re-applied on swap
    ctlNames [String],          -- control names of the current def
    initNames [String],         -- its init-only inputs (initControl)
    noteNames [Symbol],         -- noteParam names (sans gate), declaration order
    noteDefaults [Float],       -- noteParam spec.init values
    fadeTime Float,             -- per-proxy override; < 0 = use silo default
    vol Float,                  -- last monitor volume (survives reshape)
    reads [(Int, Int)],         -- (referenced proxy serial, own inlet port)
    tap Int,                    -- meter tap id, 0 = no meter
    lost Bool,                  -- its source was freed by "free all nodes":
                                -- play (or a reader's rebuild) makes it anew
}

struct Proxy {
    silo Int,
    serial Int,
    state Ref<ProxyState>,
}

struct SiloDefaults {
    fadeTime Float,
    curve FadeCurve,
    quant Float,                -- beats; 0 = off
    clock Int,
}

---------------------------------------------------------------------------
-- Module state. Top-level vars are snapshotted into functions by value, so
-- shared state lives behind Refs or in heap containers that are mutated in
-- place and never reassigned.

-- Proxy node ids start far above hand-written scripts and synthdef.play's
-- 1000+ range. Every source generation takes a FRESH id (freed ids stay
-- taken until the free executes, so ids are never reused).
let _nextNodeID = &1000000;
fn _takeNodeID() Int {
    let id = *_nextNodeID;
    _nextNodeID <- id + 1;
    id
}

let _nextSerial = &0;
fn _takeSerial() Int {
    let s = *_nextSerial;
    _nextSerial <- s + 1;
    s
}

var _defaults [Int: Ref<SiloDefaults>] = [:];  -- silo -> defaults, put! in place
var _registry = [Proxy]();                     -- every live proxy, in place
-- What each proxy's current source was built as (by serial), so a changed
-- init-only value can make the source anew without building it again.
var _built [Int: PxBuilt] = [:];

fn _siloDefaults(silo Int) Ref<SiloDefaults> {
    match (_defaults[silo]) {
        some(r): return r;
        none: 0;
    }
    let r = &SiloDefaults { fadeTime: 1.0, curve: FadeCurve.fadeEqualPower,
                            quant: 0.0, clock: 0 };
    _defaults[silo] = r;
    r
}

fn _fade(p Proxy) Float {
    let s = *p.state;
    s.fadeTime >= 0.0 ? s.fadeTime : (*_siloDefaults(p.silo)).fadeTime
}

fn _curve(p Proxy) FadeCurve = (*_siloDefaults(p.silo)).curve;

---------------------------------------------------------------------------
-- After "free all nodes"
--
-- The engine counts the bundles holding freeAllNodes each silo is sent
-- (freeAllCount). Every call that acts on a proxy compares that count to
-- the one last seen; when it has moved, every node of the silo's proxies
-- is gone, so their ids are forgotten: no anchor, source, monitor or meter,
-- and not playing. Definitions, stored params and volumes stay. A proxy
-- that had a source is marked lost: play makes it anew (PxSource.again),
-- and so does a reader's rebuild that refers to it.

var _seenFreeAll [Int: Int] = [:];  -- silo -> freeAllCount last seen, in place

fn _syncFreeAll(silo Int) Void {
    let n = freeAllCount(silo);
    match (_seenFreeAll[silo]) {
        some(seen): if (seen == n) { return; }
        none: {
            -- first sight of the silo: no proxy of it has nodes yet
            _seenFreeAll[silo] = n;
            return;
        }
    }
    _seenFreeAll[silo] = n;
    for (q : _registry) {
        if (q.silo == silo) {
            let s = *q.state;
            q.state <- ProxyState { ...s, anchor: 0, monitor: 0, src: 0,
                                    playing: false, tap: 0,
                                    lost: s.lost || s.src != 0 };
        }
    }
}

fn _sync(p Proxy) Void { _syncFreeAll(p.silo); }

-- A lost proxy's source, made anew from what it was last built as.
fn _restore(p Proxy) Void {
    let s = *p.state;
    if (!s.lost || s.building) { return; }
    match (_built[p.serial]) {
        some(b): _defineAsync(p, PxSource.again);
        none: p.state <- ProxyState { ...s, lost: false };
    }
}

---------------------------------------------------------------------------
-- Silo-wide settings

-- Default crossfade time (seconds) for redefines/play/stop in a silo.
fn fadeTime(t Float, silo Int = 0) Void {
    let r = _siloDefaults(silo);
    r <- SiloDefaults { ...(*r), fadeTime: t max(0.0) };
}

-- Per-proxy override; a negative value returns to the silo default.
fn fadeTime(p Proxy, t Float) Void {
    p.state <- ProxyState { ...(*p.state), fadeTime: t };
}

fn fadeCurve(c FadeCurve, silo Int = 0) Void {
    let r = _siloDefaults(silo);
    r <- SiloDefaults { ...(*r), curve: c };
}

-- Land redefines (and play/stop) on a beat boundary of the silo's clock;
-- 0 turns quantization off. Pattern players start and switch on this grid
-- too, unless given their own quant.
fn quant(beats Float, silo Int = 0) Void {
    let r = _siloDefaults(silo);
    r <- SiloDefaults { ...(*r), quant: beats max(0.0) };
}

-- The silo's quant() setting, in beats (0: off). Pattern players
-- (live.pattern) take it when play or replace is given no quant.
fn getQuant(silo Int = 0) Float = (*_siloDefaults(silo)).quant;

fn quantClock(clock Int, silo Int = 0) Void {
    let r = _siloDefaults(silo);
    r <- SiloDefaults { ...(*r), clock: clock };
}

---------------------------------------------------------------------------
-- Creating proxies

-- A silent placeholder proxy: no def, no nodes yet. Define it with `<-`.
-- A proxy carries one signal shape: a count of channels (a row), or any
-- shape (a Shape or its dims, as ndef([2, 2])). The default is a stereo row.
fn ndef(shape AsShape = 2, silo Int = 0) Proxy {
    _syncFreeAll(silo);
    let sh = shape asShape;
    var params [String: Float] = [:];
    let st = &ProxyState {
        shape: sh, anchor: 0, monitor: 0, src: 0,
        playing: false, building: false, pending: [PxSource](),
        params: params, ctlNames: [String](), initNames: [String](),
        noteNames: [Symbol](),
        noteDefaults: [Float](), fadeTime: -1.0,
        vol: 1.0, reads: [(Int, Int)](), tap: 0, lost: false,
    };
    let p = Proxy { silo: silo, serial: _takeSerial(), state: st };
    _registry push!(p);
    p
}

-- Create and define in one step (fire-and-forget; compile errors print).
fn ndef(f GraphFn, shape AsShape = 2, silo Int = 0) Proxy {
    let p = ndef(shape, silo);
    define(p, f);
    p
}

---------------------------------------------------------------------------
-- Symbol-keyed proxies: opt-in idempotent upsert.
--
-- ndef('drone, f) looks the name up first: re-running the same cell finds
-- the existing proxy and crossfades it (JITLib-style) instead of minting a
-- new one, so whole-cell re-runs are safe. Anonymous ndef() stays available
-- for throwaway proxies. free()/clearAll() release the name.

var _named [Symbol: Proxy] = [:];

fn ndef(name Symbol, shape AsShape = 2, silo Int = 0) Proxy {
    match (_named[name]) {
        some(p): return p;
        none: 0;
    }
    let p = ndef(shape, silo);
    _named[name] = p;
    p
}

fn ndef(name Symbol, f GraphFn, shape AsShape = 2, silo Int = 0) Proxy {
    let p = ndef(name, shape, silo);
    define(p, f);
    p
}

-- The same, from a G graph or a registered def's name.
fn ndef(f GGraphFn, shape AsShape = 2, silo Int = 0) Proxy {
    let p = ndef(shape, silo);
    define(p, f);
    p
}

fn ndef(name Symbol, f GGraphFn, shape AsShape = 2, silo Int = 0) Proxy {
    let p = ndef(name, shape, silo);
    define(p, f);
    p
}

fn _forgetName(p Proxy) Void {
    var stale = [Symbol]();
    for (k : _named keys) {
        match (_named[k]) {
            some(q): if (q.serial == p.serial) { stale push!(k); }
            none: 0;
        }
    }
    for (k : stale) { _named remove!(k); }
}

---------------------------------------------------------------------------
-- Referencing a proxy inside a graph function.
--
-- sig() emits an inlet on the def being built and records which proxy it
-- refers to; after the swap the module wires that proxy's anchor outlet
-- into the port. `drone()` is sugar for `drone sig` via the call protocol.
-- Only valid while a graph function passed to ndef/`<-` is being built, and
-- only at the top level (not inside voicer/if_/for_ bodies).

fn sig(p Proxy) S {
    let idx = `pxRefs length;
    `pxRefs = `pxRefs push(p);
    inlet(FLOAT32, (*p.state).shape, pxRefName(idx))
}

fn call(p Proxy) S = p sig;

---------------------------------------------------------------------------
-- Defining / redefining
--
-- A proxy's source is one of three things, and each `<-` crossfades to the
-- new one the same way:
--
--   p <- fn() S {...}    a synthdef graph, compiled (needs the compiler)
--   p <- fn() G {...}    a graph def of precompiled ugens (import
--                        graphugens): registered at once, no compile
--   p <- "name"          a def already registered: a library def
--                        ("u_fxReverb"), a defGraph, a defSynth
--
-- Controls are the source's inputs that have a spec (and are not
-- init-only), so set/`<-` with a map reach them the same way for all
-- three. An init-only input (initControl, a library def's maxDelayTime)
-- takes its stored value when the source node is made; setting it while
-- the source runs crossfades to a new node of the same def made with the
-- new value. In a G graph, `drone g` refers to another proxy, as `drone()`
-- does in an S graph. Patterns (live.pattern) play into any voiced source:
-- an S graph's voicer, or a voiced def (or a graph def around one) whose
-- plugin describes its note parameters.

-- Redefine: crossfade the running source to a new one built from f.
fn <-(p Proxy, f GraphFn) Void { define(p, f); }
fn ->(f GraphFn, p Proxy) Void { define(p, f); }
fn <-(p Proxy, f GGraphFn) Void { define(p, f); }
fn ->(f GGraphFn, p Proxy) Void { define(p, f); }
fn <-(p Proxy, def String) Void { define(p, def); }

-- Bulk param set: p <- ['freq: 165.0, 'cutoff: 800.0]; (or string keys).
-- Every value is stored; the ones the current source declares go out in
-- one bundle.
fn <-(p Proxy, ps [String: Float]) Void {
    let s = *p.state;
    let stored = s.params;
    var live [String: Float] = [:];
    var remake = false;
    for (k : ps keys) {
        let v = get(ps, k, 0.0);
        if (s.initNames contains(k) && _differs(stored, k, v)) { remake = true; }
        stored[k] = v;
        if (s.ctlNames contains(k)) { live[k] = v; }
    }
    if (s.src != 0 && !(live isEmpty)) {
        bundle() setInput(s.src, live) go(p.silo);
    }
    if (remake) { p _remake; }
}

fn <-(p Proxy, ps [Symbol: Float]) Void {
    var named [String: Float] = [:];
    for (k : ps keys) { named[k toString] = get(ps, k, 0.0); }
    p <- named;
}

-- Awaitable form of `<-` for scripts and tests. While a build is in
-- flight, newer redefines queue (only the newest survives) and resolve to
-- ok("queued").
fn define(p Proxy, f GraphFn) Future<Result<String, String>> = _defineAsync(p, PxSource.synth(f));
fn define(p Proxy, f GGraphFn) Future<Result<String, String>> = _defineAsync(p, PxSource.graph(f));
fn define(p Proxy, def String) Future<Result<String, String>> = _defineAsync(p, PxSource.named(def));

fn _isRegistered(p Proxy) Bool {
    for (q : _registry) { if (q.serial == p.serial) { return true; } }
    false
}

async fn _defineAsync(p Proxy, src PxSource) Result<String, String> {
    _sync(p);
    -- a freed handle being deliberately redefined re-enters the registry
    if (!(p _isRegistered)) { _registry push!(p); }
    if ((*p.state).building) {
        let s = *p.state;
        s.pending clear!;
        s.pending push!(src);
        return Result<String, String>.ok("queued");
    }
    p.state <- ProxyState { ...(*p.state), building: true };
    let result = _buildAndSwap(p, src) await;
    p.state <- ProxyState { ...(*p.state), building: false };
    match (result) {
        ok(m): 0;
        err(msg): println("live: redefine failed: " $ msg);
    }
    let s2 = *p.state;
    if (s2.pending length > 0) {
        let next = s2.pending pop!;
        _defineAsync(p, next);
    }
    result
}

async fn _buildAndSwap(p Proxy, src PxSource) Result<String, String> {
    let built = match (src) {
        synth(f): _buildSynth(p, f) await;
        graph(f): _buildGraph(p, f);
        named(def): _namedSource(def);
        again: match (_built[p.serial]) {
            some(b): Result<PxBuilt, String>.ok(b);
            none: Result<PxBuilt, String>.err("the proxy has no source to make anew");
        };
    };
    match (built) {
        err(msg): return Result<String, String>.err(msg);
        ok(b): return _swapIn(p, b) await;
    }
}

-- A synthdef graph: compile and hot-load. One def name per proxy: the
-- engine refcounts superseded defs, so the running source keeps its old
-- code and only the replacement node picks up the new build.
async fn _buildSynth(p Proxy, f GraphFn) Result<PxBuilt, String> {
    -- Build the graph with a fresh proxy-reference collector in dynamic
    -- scope; sig() calls during f() append to it.
    var `pxRefs [Proxy] = [];
    let g = makeGraph(wrapGraphFn(f));
    let refs = `pxRefs;

    if (g countNestedRefs > 0) {
        return Result<PxBuilt, String>.err(
            "proxy references (sig) inside voicer/if_/for_/switch bodies are not supported");
    }
    let (noteNames, noteDefaults) = g scanNoteParams;
    let defName = pxDefName(p.silo, p.serial);
    match (defSynthGraphChecked(g, defName, ["proxy"]) await) {
        err(msg): return Result<PxBuilt, String>.err(msg);
        ok(cpp): 0;
    }
    Result<PxBuilt, String>.ok(PxBuilt {
        defName: defName, ctls: g scanControls, inits: g scanInitControls, noteNames: noteNames,
        noteDefaults: noteDefaults, refs: refs, refPorts: g scanRefPorts })
}

-- A graph def: registered at once under the proxy's own graph def name
-- (redefining it leaves the playing node on the old one, as for a synth).
fn _buildGraph(p Proxy, f GGraphFn) Result<PxBuilt, String> {
    var `pxRefs [Proxy] = [];
    let defName = pxGraphDefName(p.silo, p.serial);
    let ok = defGraph(defName, ["proxy"], fn() Void { f() outlet; });
    let refs = `pxRefs;
    if (!ok) {
        return Result<PxBuilt, String>.err("graph def not valid (the reason is printed above)");
    }
    -- the graph def's inputs are its inlets; find the references by name
    let ins = defInputs(defName);
    var refPorts = [(Int, Int)]();
    var i = 0;
    while (i < refs length) {
        var k = 0;
        while (k < ins length) {
            if (ins[k].name == pxRefName(i)) { refPorts push!((k, i)); }
            k = k + 1;
        }
        i = i + 1;
    }
    let (noteNames, noteDefaults) = _defNoteParams(defName);
    Result<PxBuilt, String>.ok(PxBuilt {
        defName: defName, ctls: _defControls(ins), inits: _defInitInputs(ins), noteNames: noteNames,
        noteDefaults: noteDefaults, refs: refs, refPorts: refPorts })
}

-- A def already registered: nothing to build.
fn _namedSource(def String) Result<PxBuilt, String> {
    if (!(hasSynthDef(def))) {
        return Result<PxBuilt, String>.err("no def named '" $ def $ "' is registered");
    }
    if (defOutputs(def) isEmpty) {
        return Result<PxBuilt, String>.err("def '" $ def $ "' has no outputs");
    }
    let ins = defInputs(def);
    let (noteNames, noteDefaults) = _defNoteParams(def);
    Result<PxBuilt, String>.ok(PxBuilt {
        defName: def, ctls: _defControls(ins), inits: _defInitInputs(ins), noteNames: noteNames,
        noteDefaults: noteDefaults, refs: [Proxy](), refPorts: [(Int, Int)]() })
}

-- The inputs setInput may set by name: those with a spec, not init-only,
-- not a proxy reference.
fn _defControls(ins [DefPort]) [String] {
    var out = [String]();
    for (d : ins) {
        if (d.hasSpec && !d.initOnly && !(d.name isPxRefName)) { out push!(d.name); }
    }
    out
}

-- A registered voiced def's note parameters but the gate, in column order,
-- with their spec defaults: what scanNoteParams finds in an S graph (none
-- when the def does not describe them).
fn _defNoteParams(def String) ([Symbol], [Float]) {
    var names = [Symbol]();
    var defaults = [Float]();
    for (np : defNoteParams(def)) {
        if (np.name != "gate") {
            names push!(np.name toSymbol);
            defaults push!(np.init);
        }
    }
    (names, defaults)
}

-- The init-only inputs: given a value only when the node is made.
fn _defInitInputs(ins [DefPort]) [String] {
    var out = [String]();
    for (d : ins) {
        if (d.initOnly) { out push!(d.name); }
    }
    out
}

-- Referring to a proxy from a G graph: an inlet as wide as the proxy,
-- wired to its anchor after the swap. Only while a graph function passed
-- to `<-` is being built.
fn g(p Proxy) G {
    let idx = `pxRefs length;
    `pxRefs = `pxRefs push(p);
    inlet(pxRefName(idx), (*p.state).shape chans)
}

-- Bring up a built source: anchors, stored params, reference wires, then
-- the crossfade.
async fn _swapIn(p Proxy, b PxBuilt) Result<String, String> {
    let defName = b.defName;
    let ctls = b.ctls;
    let refs = b.refs;
    let refPorts = b.refPorts;

    -- the proxy was freed while the source was built: the def loaded
    -- harmlessly, but no nodes should be built for it
    if (!(p _isRegistered)) {
        return Result<String, String>.ok("abandoned (proxy was freed)");
    }
    -- "free all nodes" may have run while the source was built
    _sync(p);

    -- Anchors: this proxy's own, then every referenced proxy's.
    if (!(_ensureAnchor(p) await)) {
        return Result<String, String>.err("anchor creation failed");
    }
    for (rp : refs) {
        if (rp.silo != p.silo) {
            return Result<String, String>.err(
                "cannot reference a proxy in another silo (no cross-silo wires)");
        }
        if (!(_ensureAnchor(rp) await)) {
            return Result<String, String>.err("referenced proxy's anchor creation failed");
        }
        rp _restore;                    -- a proxy read here, lost to free all
    }

    -- Stored params filtered against the new def's controls and init-only
    -- inputs; values whose input vanished are kept for later definitions
    -- but not applied.
    var params = [(String, Float)]();
    var inits = [(String, Float)]();
    let stored = (*p.state).params;
    for (k : stored keys) {
        if (ctls contains(k)) {
            params push!((k, get(stored, k, 0.0)));
        } else if (b.inits contains(k)) {
            inits push!((k, get(stored, k, 0.0)));
        } else {
            println("live: stored param \"" $ k $ "\" has no control in the new definition (kept, not applied)");
        }
    }

    -- Reference wiring: (referenced proxy's anchor, port on the new source),
    -- plus the durable (serial, port) record reshape uses to find dependents.
    var wires = [(Int, Int)]();
    var reads = [(Int, Int)]();
    for (rp2 : refPorts) {
        let target = refs[rp2.1];
        wires push!(((*target.state).anchor, rp2.0));
        reads push!((target.serial, rp2.0));
    }

    let old = (*p.state).src;
    let newID = _takeNodeID();
    let fade = _fade(p);
    let d = *_siloDefaults(p.silo);
    let e = _runOps(swapOps(defName, newID, old, (*p.state).anchor,
                            wires, params, inits, fade), p.silo, d);
    if (e != 0) {
        return Result<String, String>.err("swap bundle rejected, engine error " $ e toString);
    }
    _built[p.serial] = b;
    p.state <- ProxyState { ...(*p.state), src: newID, ctlNames: ctls, initNames: b.inits,
                            noteNames: b.noteNames, noteDefaults: b.noteDefaults,
                            reads: reads, lost: false };
    if (old != 0) {
        _freeLater(p.silo, old, fade + 0.25 + _quantDelaySecs(d));
    }
    Result<String, String>.ok(defName)
}

---------------------------------------------------------------------------
-- Listening

-- Route the proxy to Audio Out through its monitor, fading in. vol only
-- scales what you hear; proxies reading this one get the unscaled signal.
-- Returns a Future (engine Err code) -- discard it live, await it in
-- scripts that need the monitor up before proceeding.
fn play(p Proxy, vol Float = 1.0) Future<Int> = _playAsync(p, vol);

async fn _playAsync(p Proxy, vol Float) Int {
    _sync(p);
    if (!(_ensureAnchor(p) await)) { return -1; }
    p _restore;
    let s = *p.state;
    let d = *_siloDefaults(p.silo);
    if (s.playing && s.monitor != 0) {
        return bundle() setInputX(s.monitor, 1, vol, 0.05, d.curve) go(p.silo);
    }
    var mon = s.monitor;
    var e = 0;
    if (mon == 0) {
        if (!(_ensureMonDef(s.shape))) { return -1; }
        mon = _takeNodeID();
        e = _runOps(playOps(monitorDefName(s.shape), mon, (*p.state).anchor,
                            vol, _fade(p)), p.silo, d);
    } else {
        -- monitor survives stop(); refresh volume and fade back in
        e = _runOps([PxOp.opSetInput(mon, 1, vol),
                     PxOp.opConnectX(mon, 0, 0, 0, _fade(p))], p.silo, d);
    }
    if (e == 0) {
        p.state <- ProxyState { ...(*p.state), monitor: mon, playing: true,
                                vol: vol };
    } else {
        println("live: play failed, engine error " $ e toString);
    }
    e
}

-- Fade this proxy's monitor out of Audio Out. Other playing proxies are
-- untouched; the monitor node stays for instant replay.
fn stop(p Proxy) Void {
    _sync(p);
    let s = *p.state;
    if (!s.playing || s.monitor == 0) { return; }
    let d = *_siloDefaults(p.silo);
    _runOps(stopOps(s.monitor, _fade(p)), p.silo, d);
    p.state <- ProxyState { ...(*p.state), playing: false };
}

-- Monitor volume, ramped over `fade` seconds.
fn amp(p Proxy, v Float, fade Float = 0.05) Void {
    _sync(p);
    let s = *p.state;
    p.state <- ProxyState { ...s, vol: v };
    if (s.monitor == 0) { return; }
    bundle() setInputX(s.monitor, 1, v, fade, _curve(p)) go(p.silo);
}

---------------------------------------------------------------------------
-- Params

-- Set a control (a specced input) by name on the current source. The value is stored on the
-- proxy and re-applied after every redefine (as long as the new definition
-- declares a control of that name).
--
-- An init-only input cannot change on a running node: setting one to a new
-- value crossfades to a new node of the same def made with it (no build).
fn set(p Proxy, name String, value Float) Void {
    _sync(p);
    let s = *p.state;
    let stored = s.params;
    let changed = _differs(stored, name, value);
    stored[name] = value;
    if (s.src != 0 && s.ctlNames contains(name)) {
        bundle() setInput(s.src, name, value) go(p.silo);
    }
    if (changed && s.initNames contains(name)) { p _remake; }
}

-- True unless m holds exactly v at k.
fn _differs(m [String: Float], k String, v Float) Bool {
    match (m[k]) {
        some(x): x != v;
        none: true;
    }
}

-- Make the running source anew with the stored values. While a build is
-- in flight there is nothing to do: its swap reads the stored values.
fn _remake(p Proxy) Void {
    let s = *p.state;
    if (s.src == 0 || s.building) { return; }
    _defineAsync(p, PxSource.again);
}

---------------------------------------------------------------------------
-- Reshaping

-- Change the proxy's shape (or channel count) in place. A new anchor of the
-- new shape takes over: the source feeds it, and every dependent wire and
-- the monitor crossfade from the old anchor to the new one (both carry the
-- same signal during the fade). Dependents' own definitions keep their old
-- reference shape until their next redefine; the engine broadcasts or folds
-- the mismatch in the meantime.
fn reshape(p Proxy, chans Int) Future<Int> = _reshapeAsync(p, row(chans max(1)));
fn reshape(p Proxy, sh Shape) Future<Int> = _reshapeAsync(p, sh);

async fn _reshapeAsync(p Proxy, newShape Shape) Int {
    _sync(p);
    let s = *p.state;
    if (newShape == s.shape) { return 0; }
    if (s.anchor == 0) {
        -- nothing built yet: just adopt the new shape
        p.state <- ProxyState { ...(*p.state), shape: newShape };
        return 0;
    }
    if (!(_ensureAnchorDef(newShape))) { return -1; }
    var monDef = "";
    var newMon = 0;
    if (s.playing && s.monitor != 0) {
        if (!(_ensureMonDef(newShape))) { return -1; }
        monDef = monitorDefName(newShape);
        newMon = _takeNodeID();
    }

    -- every live wire currently fed by the old anchor outlet
    var depWires = [(Int, Int)]();
    for (q : _registry) {
        let qs = *q.state;
        if (q.silo == p.silo && qs.src != 0) {
            for (r : qs.reads) {
                if (r.0 == p.serial) { depWires push!((qs.src, r.1)); }
            }
        }
    }

    let cur = *p.state;                 -- re-read after the awaits
    let newAnchor = _takeNodeID();
    let fade = _fade(p);
    let d = *_siloDefaults(p.silo);
    let e = _runOps(reshapeOps(anchorDefName(newShape), newAnchor, cur.anchor,
                               cur.src, depWires, monDef, newMon, cur.monitor,
                               cur.vol, fade), p.silo, d);
    if (e != 0) {
        println("live: reshape failed, engine error " $ e toString);
        return e;
    }
    -- a stopped monitor is kept for instant replay; point it at the new
    -- anchor (it is silent, so this rewire is inaudible)
    if (!cur.playing && cur.monitor != 0) {
        bundle() connect(newAnchor, 0, cur.monitor, 0) go(p.silo);
    }
    let margin = fade + 0.25 + _quantDelaySecs(d);
    _freeLater(p.silo, cur.anchor, margin);
    if (newMon != 0 && cur.monitor != 0) { _freeLater(p.silo, cur.monitor, margin); }
    p.state <- ProxyState { ...(*p.state), shape: newShape, anchor: newAnchor,
                            monitor: newMon != 0 ? newMon : cur.monitor };
    -- move the meter to the new anchor
    if (cur.tap != 0) {
        begin(); untap(cur.tap); go(p.silo);
        let tid = allocTapID();
        begin(); tapOutlet(newAnchor, 0, tid, TapMode.tapMeter ordinal); go(p.silo);
        p.state <- ProxyState { ...(*p.state), tap: tid };
    }
    0
}

---------------------------------------------------------------------------
-- Meters
--
-- A meter taps the anchor outlet, so it reads what dependents and the
-- monitor receive (pre-volume). Peak/rms report signal only while the
-- proxy is reachable from Audio Out (played, or read by a played proxy) --
-- an unreachable proxy does not run at all.

fn meter(p Proxy) Future<Int> = _meterAsync(p);

async fn _meterAsync(p Proxy) Int {
    _sync(p);
    let s = *p.state;
    if (s.tap != 0) { return s.tap; }
    if (!(_ensureAnchor(p) await)) { return 0; }
    let tid = allocTapID();
    begin();
    tapOutlet((*p.state).anchor, 0, tid, TapMode.tapMeter ordinal);
    let e = go(p.silo);
    if (e != 0) {
        println("live: meter failed, engine error " $ e toString);
        return 0;
    }
    p.state <- ProxyState { ...(*p.state), tap: tid };
    tid
}

fn peak(p Proxy) Float {
    _sync(p);
    let t = (*p.state).tap;
    t == 0 ? 0.0 : tapPeak(t)
}

fn rms(p Proxy) Float {
    _sync(p);
    let t = (*p.state).tap;
    t == 0 ? 0.0 : tapRms(t)
}

fn unmeter(p Proxy) Void {
    _sync(p);
    let t = (*p.state).tap;
    if (t == 0) { return; }
    begin(); untap(t); go(p.silo);
    p.state <- ProxyState { ...(*p.state), tap: 0 };
}

---------------------------------------------------------------------------
-- Lifecycle

-- Fade the source out and free it; the proxy stays (anchor, monitor,
-- stored params) and can be redefined.
fn silence(p Proxy) Void {
    _sync(p);
    p.state <- ProxyState { ...(*p.state), lost: false };
    let s = *p.state;
    if (s.src == 0) { return; }
    let d = *_siloDefaults(p.silo);
    _runOps(silenceOps(s.src, s.anchor, _fade(p)), p.silo, d);
    _freeLater(p.silo, s.src, _fade(p) + 0.25 + _quantDelaySecs(d));
    p.state <- ProxyState { ...(*p.state), src: 0 };
}

-- Fade out and free everything the proxy owns (source, monitor, anchor)
-- and unregister it. Proxies that referenced this one keep running; their
-- reference inlet falls back to silence. The handle can be redefined later,
-- which re-creates its nodes from scratch.
fn free(p Proxy) Void {
    _sync(p);
    let s = *p.state;
    let d = *_siloDefaults(p.silo);
    let fade = _fade(p);
    if (s.tap != 0) {
        begin(); untap(s.tap); go(p.silo);
    }
    if (s.playing && s.monitor != 0) {
        _runOps(stopOps(s.monitor, fade), p.silo, d);
    }
    if (s.src != 0) {
        _runOps(silenceOps(s.src, s.anchor, fade), p.silo, d);
    }
    let margin = fade + 0.25 + _quantDelaySecs(d);
    if (s.src != 0) { _freeLater(p.silo, s.src, margin); }
    if (s.monitor != 0) { _freeLater(p.silo, s.monitor, margin); }
    if (s.anchor != 0) { _freeLater(p.silo, s.anchor, margin); }
    p.state <- ProxyState { ...(*p.state), src: 0, monitor: 0, anchor: 0,
                            playing: false, tap: 0, lost: false };
    _unregister(p);
    _forgetName(p);
}

-- Free every registered proxy in the silo -- the recovery for orphaned
-- proxies whose handles were rebound. Never touches non-proxy nodes.
fn clearAll(silo Int = 0) Void {
    _syncFreeAll(silo);
    -- filter first: free() unregisters, so don't iterate _registry itself
    _registry filter(fn(q Proxy) Bool = q.silo == silo) free;
}

-- Fade every playing proxy out over `fade` seconds, then free everything.
-- Awaitable so scripts can hold the engine open until the fade completes.
fn endAll(fade Float, silo Int = 0) Future<Void> = _endAllAsync(fade, silo);

async fn _endAllAsync(fade Float, silo Int) Void {
    _syncFreeAll(silo);
    let d = *_siloDefaults(silo);
    for (q : _registry) {
        let s = *q.state;
        if (q.silo == silo && s.playing && s.monitor != 0) {
            _runOps(stopOps(s.monitor, fade), silo, d);
            q.state <- ProxyState { ...(*q.state), playing: false };
        }
    }
    delayReal(fade + 0.3) await;
    clearAll(silo);
}

fn _unregister(p Proxy) Void {
    _built remove!(p.serial);
    let keep = _registry filter(fn(q Proxy) Bool = q.serial != p.serial);
    _registry clear! append!(keep);
}

---------------------------------------------------------------------------
-- Introspection

fn dump(silo Int = 0) String {
    _syncFreeAll(silo);
    var out = "";
    for (q : _registry) {
        if (q.silo == silo) {
            let s = *q.state;
            out = out $ "px" $ q.serial toString
                $ ": shape=" $ shapeTag(s.shape)
                $ " anchor=" $ s.anchor toString
                $ " src=" $ s.src toString
                $ " monitor=" $ s.monitor toString
                $ (s.playing ? " playing" : "")
                $ (s.lost ? " lost" : "")
                $ "\n";
        }
    }
    out
}

---------------------------------------------------------------------------
-- Internals: def caching, op lowering, timed cleanup

-- The anchor and monitor defs are the engine's native _wire<N> / _gain<N>
-- (_wire2x3 for a matrix; engine/src/tzpl_builtin_defs.cpp): registered on
-- first use of a shape,
-- no plugin compile, so a proxy's plumbing is ready the instant it is
-- asked for. Only the user's own definition ever goes through clang.
-- These fail only when there is no engine at all.
fn _ensureAnchorDef(sh Shape) Bool {
    if (wireDef(sh dimsInUse) == "") {
        println("live: no engine for anchor def (" $ shapeTag(sh) $ ")");
        return false;
    }
    true
}

fn _ensureMonDef(sh Shape) Bool {
    if (gainDef(sh dimsInUse) == "") {
        println("live: no engine for monitor def (" $ shapeTag(sh) $ ")");
        return false;
    }
    true
}

-- Create the proxy's anchor node if it does not exist yet.
async fn _ensureAnchor(p Proxy) Bool {
    if ((*p.state).anchor != 0) { return true; }
    let sh = (*p.state).shape;
    if (!(_ensureAnchorDef(sh))) { return false; }
    let a = _takeNodeID();
    let e = bundle() newNode(anchorDefName(sh), a) go(p.silo);
    if (e != 0) {
        println("live: anchor node failed, engine error " $ e toString);
        return false;
    }
    p.state <- ProxyState { ...(*p.state), anchor: a };
    true
}

-- Lower a PxOp sequence to one atomic bundle and submit it -- immediately,
-- or on the silo's quant boundary when quantization is on.
fn _runOps(ops [PxOp], silo Int, d SiloDefaults) Int {
    var b = bundle();
    for (op : ops) {
        match (op) {
            opNewNode(def, id): b = b newNode(def, id);
            opNewNodeValues(def, id, vs): {
                var m [String: Float] = [:];
                for (v : vs) { m[v.0] = v.1; }
                b = b newNode(def, id, [Int](), m);
            }
            opFreeNode(id): b = b freeNode(id);
            opSetInputNamed(n, nm, v): b = b setInput(n, nm, v);
            opSetInput(n, prt, v): b = b setInput(n, prt, v);
            opSetInputX(n, prt, v, x): b = b setInputX(n, prt, v, x, d.curve);
            opConnect(sn, sp, dn, dp): b = b connect(sn, sp, dn, dp);
            opConnectX(sn, sp, dn, dp, x): b = b connectX(sn, sp, dn, dp, x, d.curve);
            opDisconnectSourceX(sn, sp, dn, dp, x):
                b = b disconnectSourceX(sn, sp, dn, dp, x, d.curve);
        }
    }
    d.quant <= 0.0
        ? b go(silo)
        : b sched(silo, d.clock, nextQuant(getBeats(d.clock) + getLatency(), d.quant))
}

-- Seconds until a quantized bundle would fire (added to free-later margins).
fn _quantDelaySecs(d SiloDefaults) Float {
    if (d.quant <= 0.0) { return 0.0; }
    let now = getBeats(d.clock);
    let target = nextQuant(now + getLatency(), d.quant);
    (target - now) * 60.0 / getTempo(d.clock)
}

-- The engine sends no fade-completion event, so freeing a faded-out node is
-- timed client-side. Skipped when "free all nodes" ran in the meantime: the
-- node is gone already (and ids are never reused).
async fn _freeLater(silo Int, id Int, secs Float) Void {
    let count = freeAllCount(silo);
    delayReal(secs) await;
    if (freeAllCount(silo) != count) { return; }
    bundle() freeNode(id) go(silo);
}
