-- audio_engine.x
-- Script wrapper for the audio engine FFI.
-- Re-exports the `audio_engine_ffi` module (registered by the bridge) so
-- users can write `import audio_engine.*;` and get both the FFI functions
-- and the enum definitions below.
-- Enums must be kept in sync with tzpl_client_interface.hpp and tzpl_plugin_abi.h.

export audio_engine_ffi.*;

enum Enable { kOff, kOn }

-- Library def names. The ugen library's defs (lang/modules/ugenlib) are
-- registered as u_<ugen> ("u_lpf"), and defs are matched by name only, so
-- the prefix is reserved: defSynth and defGraph refuse a name that starts
-- with it, except while generating the library (TZPL_UGENLIB_GEN=1 in the
-- environment). Otherwise a script could replace a library def under
-- every graph def made after it, or, with no compiler, appear to define one
-- while getting the library's.
let libraryDefPrefix = "u_";

-- An error message for defining a def named `name`, or none if it may be.
fn reservedDefNameError(name String) Option<String> {
    if (!(name startsWith(libraryDefPrefix))) { return Option<String>.none; }
    match (getEnv("TZPL_UGENLIB_GEN")) {
        Option.some(v): { if (v == "1") { return Option<String>.none; } }
        Option.none: {}
    }
    Option<String>.some("'" $ name $ "': names starting with " $ libraryDefPrefix
        $ " are reserved for the ugen library")
}

-- How a silo runs a cycle of connections between nodes. feedbackSample (the
-- default): the cycle's nodes run a sample at a time, the connection that
-- closes it a sample late, as on the per-sample engine. feedbackBlock: whole
-- blocks, that connection a block late (cheaper).
enum FeedbackMode { feedbackSample, feedbackBlock }

fn feedbackMode(silo Int, mode FeedbackMode) Void { setFeedbackMode(silo, mode ordinal); }

enum SchedPolicy {
    schedImmediate,
    schedBetterLateThanNever,
    schedOnTimeOnly,
}

enum FadeCurve {
    fadeLinear,
    fadeExponential,
    fadeSmoothstep,
    fadeEqualPower,
    fadeOutIn,
    fadeEaseInCubic,
    fadeEaseOutCubic,
}

enum Err {
    errNone,
    errInternal,
    errNodeIDAlreadyTaken,
    errNodeDefNotFound,
    errNodeNotFound,
    errNoteNotFound,
    errControlNotFound,
    errDeviceNotFound,
    errAlreadyAdded,
    errAlreadyRemoved,
    errSiloOutOfRange,
    errInputOutOfRange,
    errOutputOutOfRange,
    errNoAudioDevices,
    errAudioNotInitialized,
    errCommandsQueuedButNotSent,
    errNoActiveBundle,
    errEngineInUse,
    errCyclicConnection,
    errTypeMismatch,
    errRateMismatch,
    errChanMismatch,
    errNumPortsMismatch,
    errNotImplemented,
    errTooLate,
    errClockOutOfRange,
    errResourceLimit,
    errBadSampleBank,
    errRegionOutOfRange,
    errInitOnlyInput,
}

-- Nodes (bundled commands):
--   newNode(def, id)            a node of def `def`
--   newNode(def, id, [4])       with instantiation arguments, by position:
--                               integers that size the node (a voice count,
--                               a channel count). defArgs(def) lists what a
--                               def takes; missing ones take their defaults.
--   newNode(def, id, ["voices": 4])   the same, by name.
--   newNode(def, id, args, ["maxDelayTime": 2.0])
--                               with initial input values (args by position
--                               or by name; [Int]() for none): each named
--                               input starts at its value (or a [Float],
--                               cyclic over its channels) instead of its
--                               spec's init, from before the node first
--                               runs. The only way to give an init-only input
--                               (initControl) a value: a later setInput or
--                               connect on one refuses the bundle with
--                               errInitOnlyInput. An input name the def does
--                               not have refuses it with errInputOutOfRange.
--                               A voiced def always takes `voices`: a plugin
--                               built for a fixed maximum limits the node to
--                               that many of its voices. The bundle fails
--                               with errNotImplemented for more arguments
--                               than the def takes or a combination it has
--                               no body for, errResourceLimit for a value
--                               out of range.

-- Input values (block engine: synths have no controls; every parameter is
-- an input, and an unconnected input holds a value). Address the input by
-- port index or by name; give one value or an array, which broadcasts
-- cyclically over the addressed channels. All are bundled commands
-- (between begin() and go()/sched()), applied at the bundle's sample.
--
--   setInput(node, port, value)              step the whole input
--   setInput(node, port, value, rampTime)    ramp from the current value
--   node setInput(['cutoff: 900.0, ...])      several inputs by name (a map
--                                            with Symbol or String keys;
--                                            optional rampTime, curve)
--   setInputAt(node, port, first, values)    flat channels [first, first+n)
--   setInputBox(node, port, offset, extent, values)
--                                            a box in shape coordinates
--                                            (extent 0 = to the end)
--   setInputX(node, port, value, xfadeTime)  crossfade to the value; a
--                                            connected input fades its
--                                            signal out and is left holding it
--   impulseInput(node, port, value)          the value for one sample (a
--   impulseInputAt(node, port, first, values) trigger), then back
--
-- On a connected input setInput/setInputAt change the value it reverts to
-- when disconnected.

fn _portIndex(port Int) Int = port;
fn _portIndex(port String) Int = -1;
fn _portName(port Int) String = "";
fn _portName(port String) String = port;
fn _inputValues(v Float) [Float] = [v];
fn _inputValues(v Int) [Float] = [v toFloat];
fn _inputValues(vs [Float]) [Float] = vs;

fn setInput<P, V>(nodeID Int, port P, value V, rampTime Float = 0.0,
                  curve FadeCurve = FadeCurve.fadeLinear) Int =
	inputOp(nodeID, _portIndex(port), _portName(port), 0, 0, _inputValues(value),
	        rampTime, curve ordinal, 0);

-- Several inputs at once, by name: node setInput(["cutoff": 900.0, "res": 0.5])
-- (or with symbol keys, below).
-- Returns the first error, after attempting every input.
fn setInput(nodeID Int, inputs [String: Float], rampTime Float = 0.0,
            curve FadeCurve = FadeCurve.fadeLinear) Int {
	var err = 0;
	for (k : inputs keys) {
		let e = setInput(nodeID, k, get(inputs, k, 0.0), rampTime, curve);
		if (err == 0) { err = e; }
	}
	err
}

-- The same with symbol names: node setInput(['cutoff: 900.0, 'res: 0.5]).
fn setInput(nodeID Int, inputs [Symbol: Float], rampTime Float = 0.0,
            curve FadeCurve = FadeCurve.fadeLinear) Int {
	var err = 0;
	for (k : inputs keys) {
		let e = setInput(nodeID, k toString, get(inputs, k, 0.0), rampTime, curve);
		if (err == 0) { err = e; }
	}
	err
}

fn setInputAt<P, V>(nodeID Int, port P, first Int, value V, rampTime Float = 0.0,
                    curve FadeCurve = FadeCurve.fadeLinear) Int {
	let vs = _inputValues(value);
	inputOp(nodeID, _portIndex(port), _portName(port), first, vs length, vs,
	        rampTime, curve ordinal, 0)
}

fn setInputBox<P, V>(nodeID Int, port P, offset [Int], extent [Int], value V,
                     rampTime Float = 0.0, curve FadeCurve = FadeCurve.fadeLinear) Int =
	inputOpBox(nodeID, _portIndex(port), _portName(port), offset, extent,
	           _inputValues(value), rampTime, curve ordinal, 0);

fn setInputX<P, V>(nodeID Int, port P, value V, xfadeTime Float,
                   curve FadeCurve = FadeCurve.fadeLinear) Int =
	inputOp(nodeID, _portIndex(port), _portName(port), 0, 0, _inputValues(value),
	        xfadeTime, curve ordinal, 1);

fn impulseInput<P, V>(nodeID Int, port P, value V) Int =
	inputOp(nodeID, _portIndex(port), _portName(port), 0, 0, _inputValues(value),
	        0.0, 0, 2);

fn impulseInputAt<P, V>(nodeID Int, port P, first Int, value V) Int {
	let vs = _inputValues(value);
	inputOp(nodeID, _portIndex(port), _portName(port), first, vs length, vs, 0.0, 0, 2)
}

-- One zone of a sample bank: a sound file covering an inclusive pitch and
-- velocity range (MIDI 0-127). rootKey is the note at which the sample
-- plays back unshifted; loopStart/loopEnd are a sustain loop in frames of
-- the source file (loopEnd exclusive, fractional values allowed). Negative
-- rootKey / loopStart / loopEnd mean "take it from the file's instrument
-- metadata" (the WAV smpl or AIFF INST chunk); where the file has none
-- either, rootKey defaults to loKey and the zone has no loop. Each zone's
-- (pitch, velocity) rectangle is a tile: no two tiles may cover the same
-- cell, but two zones may share a pitch range if their velocity ranges are
-- disjoint (velocity layering), and vice versa.
struct SampleZone {
    path String;
    loKey Int;
    hiKey Int;
    loVel Int;
    hiVel Int;
    rootKey Int;
    loopStart Float;
    loopEnd Float;
}

fn sampleZone(path String, loKey Int, hiKey Int = -1, loVel Int = 0,
              hiVel Int = 127, rootKey Int = -1,
              loopStart Float = -1.0, loopEnd Float = -1.0) SampleZone {
    SampleZone { path: path, loKey: loKey, hiKey: hiKey < 0 ? loKey : hiKey,
                 loVel: loVel, hiVel: hiVel, rootKey: rootKey,
                 loopStart: loopStart, loopEnd: loopEnd }
}

-- Loads a sample bank into a node's bank slot (bundled command, like
-- loadBuffer). Files load and zones validate at submit on the calling
-- thread; a bad spec (including an explicit loop with loopEnd <= loopStart
-- or loopEnd past the end of the file) or missing file returns
-- errBadSampleBank.
fn loadSampleBank(nodeID Int, bankID Int, zones [SampleZone]) Int {
    loadSampleBank(nodeID, bankID,
        zones map(fn(z SampleZone) String { z.path }),
        zones map(fn(z SampleZone) Int { z.loKey }),
        zones map(fn(z SampleZone) Int { z.hiKey }),
        zones map(fn(z SampleZone) Int { z.loVel }),
        zones map(fn(z SampleZone) Int { z.hiVel }),
        zones map(fn(z SampleZone) Int { z.rootKey }),
        zones map(fn(z SampleZone) Float { z.loopStart }),
        zones map(fn(z SampleZone) Float { z.loopEnd }))
}

-- Signal tap modes (see tapOutlet / tapMaster).
enum TapMode {
    tapMeter,   -- peak/rms only
    tapScope,   -- peak/rms plus a sample FIFO, read with tapSamples
}

-- Spawn a coroutine task on slot `clock` of the CURRENT silo (call from silo
-- task code, e.g. inside start()). The coroutine yields beat-deltas (Float):
-- after each yield it resumes that many beats later; returning from the
-- coroutine (next -> None) stops the task. Returns a task id.
fn spawn(clock Int, c Coroutine<Float>) Int {
    scheduleTask(clock, fn() Float {
        let r = c next;
        if (r isSome) { r unwrap } else { 0.0 - 1.0 }
    })
}

-- A def's ports (any def: a compiled synthdef, a built-in, a graph def).
--   defInputs("lpf") / defOutputs("lpf")   the ports, in port order
--   hasSynthDef("lpf")                     is a def of that name registered
-- shape is the dims in use, outermost first ([] for a scalar); elem is the
-- element type (0 i32, 1 i64, 2 f32, 3 f64). lo/hi/init are the port's
-- control spec when hasSpec; init is the value an unconnected input holds.
-- initOnly marks an init-only input (initControl): give it a value with
-- newNode's initial values; setInput and connect on it are refused.
struct DefPort {
    name String,
    shape [Int],
    elem Int,
    hasSpec Bool,
    lo Float,
    hi Float,
    init Float,
    initOnly Bool,
}

fn _defPorts(def String, outs Bool) [DefPort] =
    _defPortsFrom(defPortNames(def, outs), defPortData(def, outs));

fn _defPortsFrom(names [String], data [Float]) [DefPort] {
    var ports = [DefPort]();
    var i = 0;
    while (i < names length && (i + 1) * 13 <= data length) {
        let at = i * 13;
        let rank = data[at] toInt;
        var dims = [Int]();
        var k = 0;
        while (k < rank) { dims push!(data[at + 1 + k] toInt); k = k + 1; }
        ports push!(DefPort {
            name: names[i], shape: dims, elem: data[at + 5] toInt,
            hasSpec: data[at + 6] != 0.0,
            lo: data[at + 7], hi: data[at + 8], init: data[at + 9],
            initOnly: data[at + 12] == 1.0 });
        i = i + 1;
    }
    ports
}

-- A voiced def's note parameters, the gate first, as its plugin describes
-- them (empty when it does not). A parameter covers `columns` columns of
-- the def's `notes` input from `column`; a noteOn's params start at column
-- 1. initOnly marks an init-only note parameter (initNoteParam): fixed for
-- each note, its value given by noteOn; noteSetParams on it is refused.
struct NoteParamPort {
    name String,
    column Int,
    columns Int,
    lo Float,
    hi Float,
    init Float,
    initOnly Bool,
}

fn defNoteParams(def String) [NoteParamPort] {
    let names = defNoteParamNames(def);
    let data = defNoteParamData(def);
    var out = [NoteParamPort]();
    var i = 0;
    while (i < names length && (i + 1) * 7 <= data length) {
        let at = i * 7;
        out push!(NoteParamPort {
            name: names[i], column: data[at] toInt, columns: data[at + 1] toInt,
            lo: data[at + 2], hi: data[at + 3], init: data[at + 4],
            initOnly: data[at + 6] == 1.0 });
        i = i + 1;
    }
    out
}

fn defInputs(def String) [DefPort] = _defPorts(def, false);
fn defOutputs(def String) [DefPort] = _defPorts(def, true);

-- The ports of a node made with instantiation arguments `args` (their
-- shapes may depend on them). Empty if the def refuses the arguments.
fn defInputs(def String, args [Int]) [DefPort] =
    _defPortsFrom(defPortNames(def, false), defPortData(def, false, args));
fn defOutputs(def String, args [Int]) [DefPort] =
    _defPortsFrom(defPortNames(def, true), defPortData(def, true, args));

-- The instantiation arguments newNode takes for a def, in order, each with
-- its default. Empty for a def that takes none.
struct DefArg {
    name String,
    init Int,
}

fn defArgs(def String) [DefArg] {
    let names = defArgNames(def);
    let inits = defArgDefaults(def);
    var out = [DefArg]();
    var i = 0;
    while (i < names length) { out push!(DefArg { names[i], inits[i] }); i = i + 1; }
    out
}

-- Arguments given by name, as the positional list newNode takes. Ones not
-- named take their defaults. none (with the reason printed) for a name the
-- def does not have.
fn positionalArgs(def String, named [String: Int]) Option<[Int]> {
    let names = defArgNames(def);
    var out = defArgDefaults(def);
    for (k : named keys) {
        var at = -1;
        var i = 0;
        while (i < names length) { if (names[i] == k) { at = i; } i = i + 1; }
        if (at < 0) {
            println("def '" $ def $ "' has no argument named '" $ k $ "'"
                $ (names isEmpty ? " (it takes none)" : " (it takes: " $ names join(", ") $ ")"));
            return Option<[Int]>.none;
        }
        out[at] = named[k] unwrap;
    }
    Option.some(out)
}

fn newNode(def String, id Int, named [String: Int]) Int {
    match (positionalArgs(def, named)) {
        some(args): newNode(def, id, args);
        -- No def accepts a 0: the bundle is refused when submitted.
        none: newNode(def, id, [0]);
    }
}

-- With initial input values (see the list above).
fn newNode(def String, id Int, args [Int], values [String: [Float]]) Int {
    var names [String] = [];
    var counts [Int] = [];
    var flat [Float] = [];
    for (k : values keys) {
        let v = values[k] unwrap;
        names push!(k);
        counts push!(v length);
        flat append!(v);
    }
    newNodeValues(def, id, args, names, counts, flat)
}
fn newNode(def String, id Int, args [Int], values [String: Float]) Int {
    var m [String: [Float]] = [:];
    for (k : values keys) { m[k] = [values[k] unwrap]; }
    newNode(def, id, args, m)
}
fn newNode(def String, id Int, named [String: Int], values [String: [Float]]) Int {
    match (positionalArgs(def, named)) {
        some(args): newNode(def, id, args, values);
        none: newNode(def, id, [0], values);
    }
}
fn newNode(def String, id Int, named [String: Int], values [String: Float]) Int {
    match (positionalArgs(def, named)) {
        some(args): newNode(def, id, args, values);
        none: newNode(def, id, [0], values);
    }
}
