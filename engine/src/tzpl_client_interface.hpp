// Tzopilotl
// Copyright (C) 2026 James McCartney
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
//  tzpl_client_interface.hpp
//  audio engine
//
//  Created by James McCartney on 2/4/21.
//

#ifndef tzpl_client_interface_h
#define tzpl_client_interface_h

#include "tzpl_plugin_abi.h"
#include "tzpl_common.hpp"
#include "tzpl_audio_backend.hpp"
#include "tzpl_tap.hpp"   // TapMode, TapOwnerKind (used in default arguments)
#include "tzpl_fade_curves.hpp"
#include <memory>
#include <span>

namespace engine {

enum Enable { kOff, kOn };

enum SchedPolicy {
    schedImmediate,
    schedBetterLateThanNever,
    schedOnTimeOnly,
};

// FadeCurve: see tzpl_fade_curves.hpp.

// A part of an input port's tensor, for value operations. Values given with
// it are broadcast cyclically over its channels (row-major order).
struct Region {
    enum Kind : u8 { whole, range, box };
    Kind kind = whole;
    int first = 0, count = 0;          // range: flat channels [first, first+count)
    u32 offset[TZPL_MAX_RANK] = {};    // box, in shape coordinates
    u32 extent[TZPL_MAX_RANK] = {};

    static Region all() { return Region{}; }
    static Region channels(int first, int count) {
        Region r; r.kind = range; r.first = first; r.count = count; return r;
    }
    static Region element(int flatIndex) { return channels(flatIndex, 1); }
    // A box: offset/extent per dimension (row-major, like tzpl_Shape).
    static Region boxed(u32 const off[TZPL_MAX_RANK], u32 const ext[TZPL_MAX_RANK]) {
        Region r; r.kind = box;
        for (int d = 0; d < TZPL_MAX_RANK; ++d) { r.offset[d] = off[d]; r.extent[d] = ext[d]; }
        return r;
    }
};


struct Engine;
struct NodeDef;
struct Silo;
// struct Buffer removed -- use tzpl_Buffer from plugin ABI

using LoadNodeDefFun = void (*)(Engine* e);

struct AudioStreamParameters {
    const char* deviceName;
    const char* inputDeviceName = nullptr; // nullptr or "" = same as output device
    int channels;
    int firstChannel;
    int inputChannels = 0;
    int firstInputChannel = 0;
    int bufferFrames;
    f64 sampleRate;
};

struct PortAddr {
    i64 nodeID; // the node containing the port.
    int index; // the index of the port, starting at zero.
};

struct EngineConfig {
    int numSilos = 4;
    int numTempoClocks = 1; // beat-based TempoClock slots per silo
    // Most samples a synth processes per call (a multiple of 4, <= 1024).
    // Device buffers are processed in chunks of up to this many samples.
    int blockSize = 64;
};

// Create a real-time engine. `backend` selects the audio device backend;
// nullptr (the default) uses RtAudio (CoreAudio on macOS, ALSA on Linux).
Engine* newEngine(EngineConfig const& config, AudioStreamParameters& streamParams,
                  std::unique_ptr<AudioBackend> backend = nullptr);

// Construct an engine for non-real-time (offline) rendering. No audio device
// is opened; the caller drives processing via renderNRTBlock(). The provided
// AudioStreamParameters fields used are: sampleRate, bufferFrames, channels.
// Other fields (deviceName, input*) are ignored.
Engine* newEngineNRT(EngineConfig const& config, AudioStreamParameters& streamParams);

// Render one block of NRT audio into outBuffer. Writes
// streamParams.bufferFrames * streamParams.channels float32 samples (interleaved).
// Drains NRT command and dead-node queues after the block.
// The engine must have been created via newEngineNRT().
void renderNRTBlock(Engine* e, f32* outBuffer);

// Copy all non-superseded node defs from one engine to another. The new
// engine gets its own NodeDef objects but shares the underlying PortInfo
// arrays. Skips "Audio Out" / "Audio In" since each engine creates its own.
// Each copy retains its own dlopen refcount so the dylib stays loaded even
// if the source engine hot-reloads (and dlcloses) the original.
void copyNodeDefs(Engine* from, Engine* to);

void freeEngine(Engine* e);

void startAudio(Engine* e);
void stopAudio(Engine* e);

void printDevices(Engine* e);

bool isAudioRunning(Engine* e);

void masterGain(Engine* e, f32 gain); // post safety limiter
// Panic mute: forces the master stage to zero without touching the gain, so
// unmuting restores the previous level exactly.
void masterMute(Engine* e, bool mute);
bool masterMuted(Engine* e);
void safetyLimiter(Engine* e, Enable onoff); // default is on.

// Feedback between nodes: how a silo runs a cycle of connections. sample (the
// default): its nodes a sample at a time, the connections closing it a sample
// late, as on the per-sample engine. block: whole blocks, those connections a
// block late (cheaper; a SuperCollider-style one-block delay).
enum class FeedbackMode { sample = 0, block = 1 };
void feedbackMode(Engine* e, int silo, FeedbackMode m);
FeedbackMode feedbackMode(Engine* e, int silo);

// Current values, for UI that has to show what the engine is doing (a script
// or an OSC message can set either at any time). Read-only and unsynchronized
// -- fine for display, not for RT decisions.
f32 masterGain(Engine* e);
bool safetyLimiterEnabled(Engine* e);

// Set the channel offset for a silo's output in the hardware buffer.
// Must be called inside a begin()/go() bundle.
tzpl_SErr channelOffset(i32 offset);

// non real time commands
bool loadDefs(Engine* e, const char* dirPath);
bool loadDef(Engine* e, const char* dirPath, const char* defName);

// Add a synthdef (from tzpl_plugin_abi) to the engine's def table.
// `bufs` / `tags` / `banks` (optional) carry the plugin's sample buffer
// descriptors, category tags, and sample bank descriptors from its
// "loadBufferDefs" / "loadTags" / "loadSampleBankDefs" symbols;
// `swapSampleBank` is its optional "swapSampleBank" symbol (required for the
// engine to service loadSampleBank/replaceSampleBank on the def's nodes).
void addSynthDef(Engine* e, tzpl_SynthDef const& def, void* dlHandle = nullptr,
                 tzpl_BufferDefList const* bufs = nullptr,
                 tzpl_TagList const* tags = nullptr,
                 tzpl_SampleBankDefList const* banks = nullptr,
                 tzpl_SwapSampleBankFun swapSampleBank = nullptr,
                 // Instantiation arguments ("loadArgDefs"). nullptr: read the
                 // symbol from dlHandle, if there is one.
                 tzpl_ArgDefList const* argDefs = nullptr,
                 // Note parameters ("loadNoteParamDefs"), the same way.
                 tzpl_NoteParamDefList const* noteParams = nullptr);

// Static plugins (tzpl_StaticPlugin in the plugin ABI): defs linked into the
// host, for platforms with no compiler or no dlopen. setStaticPlugins names
// the host's table once, at startup (the table must outlive the process's
// engines); registerStaticPlugins then registers every plugin in it on an
// engine, through the same ABI and array checks a dylib passes, and returns
// how many it registered. Without a table it registers nothing.
void setStaticPlugins(tzpl_StaticPlugin const* const* table, int count);
int registerStaticPlugins(Engine* e);

// A graph def: a graph of nodes defined ahead of time and instantiated, all at
// once, as ONE node -- a subgraph node -- by newNode(name, id). In the outer
// graph it is an ordinary node (connect, setInput by inlet name, crossfades,
// replaceNode, taps on its outlets). Its inner nodes are fixed: they cannot be
// addressed or rewired, and their run order is worked out here, at
// definition, never on the audio thread. Patching into or out of a subgraph
// node costs nothing extra: an inner node reads the outer source's buffers
// directly, and an outer destination reads the inner node's output buffers
// directly. One level only: an inner node cannot itself be a graph def.
struct GraphDefDesc {
    std::string name;
    // The inner nodes, by def name; everything below refers to them by index.
    std::vector<std::string> nodes;
    // An inner connection. An input takes one source (sum with an explicit
    // node); the source's shape must broadcast to the input's. Links may
    // form cycles, run under the silo's feedbackMode like outer ones.
    struct Link { int srcNode, srcPort, dstNode, dstPort; };
    std::vector<Link> links;
    // A fixed value for an inner input that nothing feeds (values repeat
    // cyclically over its channels). Unlisted inputs hold their spec's init.
    struct Value { int node, port; std::vector<f64> values; };
    std::vector<Value> values;
    // An input of the subgraph node, feeding one or more inner inputs. Its
    // type is that of the first one (it must broadcast to the others); its
    // spec is `spec` when hasSpec, else the first one's. An inlet named
    // "notes" feeding the `notes` input of a voiced inner def makes the
    // graph def voiced.
    struct Dst { int node, port; };
    struct Inlet {
        std::string name;
        std::vector<Dst> dsts;
        bool hasSpec = false;
        tzpl_ControlSpec spec{};
    };
    std::vector<Inlet> inlets;
    // An output of the subgraph node: an inner node's output. Inner nodes
    // that reach no outlet are dropped.
    struct Outlet { std::string name; int node, port; };
    std::vector<Outlet> outlets;
    std::vector<std::string> tags;

    // Instantiation arguments (see newNode). `args` are the graph def's own:
    // newNode(name, id, args) takes them like any def's. `nodeArgs` gives an
    // inner node the arguments ITS def takes, each a constant, one of the
    // graph def's arguments (by index), or an expression of them (`expr`);
    // inner nodes not listed are made with their defaults. Arguments change shapes, never the patch: the run
    // order is still fixed here. Links are checked at the default arguments
    // now, and again for the arguments of each node made (newNode fails
    // with errChanMismatch if a shape no longer broadcasts).
    struct Arg { std::string name; i64 init = 1; };
    std::vector<Arg> args;
    // An expression of the graph def's arguments, in postfix order: a size
    // such as twice an argument, or half of one. It must come to an integer
    // of at least 1 for the arguments a node is made with (a division that
    // leaves a remainder refuses the node; CeilDiv rounds up instead).
    struct ArgOp {
        enum { Const, Arg, Add, Mul, Div, Lcm, CeilDiv };
        int op = Const;
        i64 v = 0;            // Const: the value; Arg: the index in `args`
    };
    // value: the constant, or the index in `args`; `expr`, when not empty,
    // is used in place of both.
    struct ArgRef { bool isRef = false; i64 value = 1; std::vector<ArgOp> expr; };
    struct NodeArgs { int node; std::vector<ArgRef> args; };
    std::vector<NodeArgs> nodeArgs;

    // Buffers and sample banks of the subgraph node: buffer k (bufID k, as
    // a plugin's are numbered) is the inner buffers `binds` lists -- inner
    // node `node`'s buffer `id`. Loading, resizing or replacing buffer k of
    // the subgraph node puts the same tzpl_Buffer in each of them (several
    // oscillators can read one table), and it is freed once. The binds of
    // one buffer must agree on its signal type. An inner buffer bound to
    // none stays as the plugin leaves it. Banks likewise.
    struct Bind { int node; i64 id; };
    struct Store { std::string name; std::vector<Bind> binds; };
    std::vector<Store> buffers;
    std::vector<Store> banks;
};

// Register a graph def under desc.name (NRT; superseding an older def of
// that name like any redefinition). Inner def names are resolved now, so a
// later redefinition of one does not change this graph def. On failure
// nothing is registered and `errMsg`, if given, says what was wrong.
tzpl_SErr defineGraph(Engine* e, GraphDefDesc const& desc, std::string* errMsg = nullptr);

// Collect the names of all registered node defs.
void listNodeDefs(Engine* e, std::vector<std::string>& names);

// Full def metadata for UI/introspection (plugin browser).
struct PortDesc {
    std::string name;
    tzpl_SignalType type{};
    bool hasSpec = false;
    tzpl_ControlSpec spec{};
};

struct BufferDesc {
    std::string name;
    tzpl_SignalType type{};
    i64 bufID = 0;
};

struct SampleBankDesc {
    std::string name;
    i64 bankID = 0;
};

// One note parameter of a voiced def: columns [firstColumn, firstColumn +
// numColumns) of its `notes` input (the gate is column 0). An init-only one
// is fixed for each note: noteOn gives it its value, and a noteSetParams
// that changes it is refused (tzpl_errInitOnlyInput).
struct NoteParamDesc {
    std::string name;
    int firstColumn = 0;
    int numColumns = 1;
    tzpl_ControlSpec spec{};
    bool initOnly = false;
};

// One instantiation argument of a def: a dimension, and its default.
struct ArgDesc {
    std::string name;
    i64 init = 1;
};

struct DefDesc {
    std::string name;
    std::vector<PortDesc> ins;
    std::vector<PortDesc> outs;
    std::vector<BufferDesc> buffers;
    std::vector<SampleBankDesc> banks;
    std::vector<std::string> tags;  // embedded category tags (may be empty)
    bool voiced = false;            // has a "notes" input driven by the voicer
    int maxVoices = 0;
    // Voiced: its note parameters, gate first (empty when the plugin does
    // not describe them: "loadNoteParamDefs").
    std::vector<NoteParamDesc> noteParams;
    // The arguments newNode takes for this def (see newNode). The ports
    // above are those of a node made with every argument at its default.
    std::vector<ArgDesc> args;
};

// Copy the full metadata of def `defName`. Returns false if no such def.
bool getDefDesc(Engine* e, const char* defName, DefDesc& out);
// The same for a node made with `args`: its ports have the shapes those
// arguments give. Fails as newNode would for arguments the def refuses.
tzpl_SErr getDefDesc(Engine* e, const char* defName, std::span<i64 const> args, DefDesc& out);

// The same for live node `nodeID` of `silo`: its def's metadata, with the
// port shapes its arguments gave it. Reads the topology shadow (so it sees
// the node once its bundle has executed). errNodeNotFound if there is none.
tzpl_SErr getNodeDefDesc(Engine* e, int silo, i64 nodeID, DefDesc& out);

// Copy metadata for all non-superseded defs, sorted by name.
void listDefDescs(Engine* e, std::vector<DefDesc>& out);

// Live-graph snapshot (graph view). Copies the engine's NRT topology
// shadow, which tracks bundles as they EXECUTE (not as they are
// submitted): scheduled bundles appear when their beat fires. Hidden
// helper nodes (mixers/xfaders) never appear; fan-in shows as multiple
// conns into the same inlet.
struct LiveNodeDesc {
    i64 nodeID = 0;
    std::string defName;
    // The arguments the node was made with (empty: none). Its ports are
    // getDefDesc(e, defName, args, ...).
    std::vector<i64> args;
};

struct ConnDesc {
    i64 srcNode = 0; int srcPort = 0;
    i64 dstNode = 0; int dstPort = 0;
};

struct GraphDesc {
    u64 generation = 0;             // graphGeneration() sampled with the copy
    std::vector<LiveNodeDesc> nodes; // sorted by nodeID
    std::vector<ConnDesc> conns;
};

// Monotonic counter, bumped whenever any silo's topology changes or a def
// is (re)registered. Lock-free; poll cheaply and re-snapshot on change.
u64 graphGeneration(Engine* e);

// Number of parallel silos (graph views are per-silo).
int numSilos(Engine* e);

// Deep-copy silo `silo`'s topology shadow. Returns false if out of range.
bool getGraphDesc(Engine* e, int silo, GraphDesc& out);

// A loadable plugin dylib discovered on disk (not necessarily loaded).
struct PluginFile {
    std::string name;  // derived from the filename stem ("<name>_synth[_rN]")
    std::string path;  // newest revision found
};

// Scan `dirs` recursively for plugin dylibs, one entry per name (highest
// revision wins within a dir; earlier dirs shadow later ones). Sorted by
// name. Pure directory listing -- never dlopens anything.
void listPluginFiles(std::vector<std::string> const& dirs,
                     std::vector<PluginFile>& out);

// Introspect a plugin file without registering it: dlopen, read the def
// metadata, dlclose. Results (including failures) are cached by path + file
// mtime, so repeated calls never reload the same plugin. Returns false if
// the file is missing or does not export a plugin `load` symbol.
bool getPluginFileDesc(char const* path, DefDesc& out);

// Load one plugin dylib file and register its def with the engine.
bool loadOneDef(Engine* e, const char* path);
    
f64 getStreamTime(Engine* e); // audio must be initialized, else exception.

// real time commands

// Real time commands are queued up and are not submitted for execution
// until either go() or sched() are called.
// This allows to ensure that a group of commands can be executed atomically in real time.

// begin a bundle. The target silo is chosen at submit time (go/sched).
tzpl_SErr begin(Engine* e);

// sched() submits the bundle to `silo`, scheduled at the given beat on tempo
// clock `clock` (0 .. numTempoClocks-1). The bundle is late-bound: it fires when
// that clock's beat reaches `beat`, tracking any tempo changes made in the meantime.
// If SchedPolicy is immediate, the bundle executes as soon as received (clock/beat ignored).
// If SchedPolicy is onTimeOnly, the bundle is discarded if the beat is already past.
// If SchedPolicy is betterLateThanNever (the default) it executes even if the beat is past.
//
// Submit validates and materializes every queued command against the chosen
// silo. On the first error the ENTIRE bundle is discarded (nothing is applied)
// and that error is returned. The bundle is always closed on return, success
// or failure. Beat-scheduled bundles are re-checked on the audio thread at
// execution time; a command whose target no longer exists then is silently
// dropped.
tzpl_SErr sched(int silo, int clock, f64 beat, SchedPolicy policy = schedBetterLateThanNever);

// go() is a convenience for immediate execution (SchedPolicy::immediate).
tzpl_SErr go(int silo);

// Tempo control. These are broadcast to clock slot `clock` on every silo so the
// slot stays in sync across silos. Not part of a begin()/sched() bundle.
// setTempo sets the tempo immediately; schedTempoChange ramps toward targetBPM
// over rampBeats beats, starting when the clock reaches atBeat.
tzpl_SErr setTempo(Engine* e, int clock, f64 bpm);
tzpl_SErr schedTempoChange(Engine* e, int clock, f64 atBeat, f64 targetBPM, f64 rampBeats);

// Query the current beat / tempo (BPM) of a clock slot (read from silo 0; all
// silos are kept in sync). Returns 0 on an invalid clock index.
f64 clockBeats(Engine* e, int clock);
f64 clockTempoBPM(Engine* e, int clock);

// Snapshot engine clock `clock` for an NRT follower (the lang tempo
// scheduler): current beat position and the seconds until the clock reaches
// `targetBeat` under its CURRENT ramp (in-flight ramps included; tempo
// changes still queued for a future beat are not -- followers re-check).
// Returns false when the clock cannot advance (no engine, slot out of
// range, audio not running), so the follower can fall back to its own
// internal timeline.
bool clockQuery(Engine* e, int clock, f64 targetBeat,
                f64& beatsNow, f64& secsUntil);

// Add a pre-built Command to the current bundle.
// The Command must be heap-allocated; ownership is transferred.
struct Command;
void sendCommand(Command* cmd);

// All of the following commands are queued up and are not submitted for execution
// until either go() or sched() are called.
// create or free nodes.
tzpl_SErr newNode(const char* defName, i64 nodeID);
// With instantiation arguments: integers that size this node -- a voice
// count, a channel count (the plugin symbol "loadArgDefs"; DefDesc::args
// lists what a def takes). Missing trailing arguments take their defaults,
// so newNode(def, id) is every default. The node's ports have the shapes the
// arguments give (getDefDesc with args). The bundle is refused with
// tzpl_errNotImplemented for more arguments than the def takes, with
// tzpl_errResourceLimit for one below 1, and with whatever the plugin
// answers for arguments it does not accept.
//
// A voiced def WITHOUT "loadArgDefs" takes one argument all the same,
// `voices`, 1 .. the def's maximum: the plugin was built for a maximum, and
// a node limited to fewer never plays the rest (the plugin skips idle
// voices). So newNode(def, id, [4]) means four voices either way.
// See devplans/DYNAMIC_SHAPE_ABI.md.
tzpl_SErr newNode(const char* defName, i64 nodeID, std::span<i64 const> args);
// With initial input values: each named input starts at `values` (repeated
// cyclically over its channels) instead of its spec's init, from before the
// node's plugin init runs. This is the only way to give an init-only input
// (type.rate tzpl_initRate, synthdef's initControl) a value: a bundle that
// sets or connects one later is refused with tzpl_errInitOnlyInput. A name
// the def has no input for refuses the bundle with tzpl_errInputOutOfRange.
struct InputValue {
    std::string port;
    std::vector<f64> values;
};
tzpl_SErr newNode(const char* defName, i64 nodeID, std::span<i64 const> args,
                  std::span<InputValue const> values);
tzpl_SErr freeNode(i64 nodeID);
tzpl_SErr freeAllNodes();
// How many bundles holding freeAllNodes have been submitted to the silo
// (any thread). -1 for a silo out of range.
i64 freeAllCount(Engine* e, int silo);

// node connections
tzpl_SErr connect(PortAddr src, PortAddr dst, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr disconnectInput(PortAddr dst, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr disconnectSource(PortAddr src, PortAddr dst, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr disconnectOutput(PortAddr src);
tzpl_SErr disconnectNode(i64 nodeID);

// all inputs connected to oldSrc will be moved or crossfaded to newSrc
tzpl_SErr reconnectOutput(PortAddr oldSrc, PortAddr newSrc, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);

tzpl_SErr replaceNode(i64 oldNodeID, i64 newNodeID, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);

// Value operations on an input's own stages. An unconnected input channel
// holds a value; these change it at the bundle's time, sample-accurately:
//   setInput     a step, or with rampTime > 0 a ramp from the current value
//                (on `curve`). Ramps start between samples when the bundle's
//                beat falls there.
//   setInputX    crossfade to constants over xfadeTime: a ramp when the
//                input is unconnected; when it is connected, its signal is
//                crossfaded out to the constants (whole port only) and the
//                input is left unconnected holding them.
//   impulseInput the value at the bundle's sample only, then back (triggers).
// On a connected input setInput changes the value the input reverts to when
// it is disconnected. `values` are broadcast cyclically over the region.
// i64 inputs are carried as f64 (exact to 2^53).
tzpl_SErr setInput(PortAddr dst, Region const& region, std::span<f64 const> values,
                   f64 rampTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr setInput(i64 nodeID, char const* portName, Region const& region,
                   std::span<f64 const> values, f64 rampTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr setInputX(PortAddr dst, Region const& region, std::span<f64 const> values,
                    f64 xfadeTime, FadeCurve curve = fadeLinear);
tzpl_SErr setInputX(i64 nodeID, char const* portName, Region const& region,
                    std::span<f64 const> values, f64 xfadeTime, FadeCurve curve = fadeLinear);
tzpl_SErr impulseInput(PortAddr dst, Region const& region, std::span<f64 const> values);
tzpl_SErr impulseInput(i64 nodeID, char const* portName, Region const& region,
                       std::span<f64 const> values);

// Older whole-port forms: set channels [0, numValues) (no broadcasting);
// xfadeTime > 0 is setInputX.
tzpl_SErr setInput(PortAddr inPort, int numValues, f32 const* values, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr setInput(PortAddr inPort, int numValues, f64 const* values, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr setInput(PortAddr inPort, int numValues, i32 const* values, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);
tzpl_SErr setInput(PortAddr inPort, int numValues, i64 const* values, f64 xfadeTime = 0., FadeCurve curve = fadeLinear);

// Shared input: one process-global table of continuously varying values
// (mouse position in the reserved slots, free slots for user values). Write
// from any non-RT thread; plugin graphs read it at audio rate via the
// sharedIn ugen -- no command traffic, no scheduling. Unlike setInput,
// changes are NOT sample-accurately scheduled and are not bundled. See
// tzpl_SharedInput in tzpl_plugin_abi.h for slot assignments.
tzpl_SharedInput* sharedInput();
tzpl_SErr setSharedInput(int slot, f32 value);
f32 getSharedInput(int slot);

// Signal taps: RT -> NRT readback of a node outlet for meters/scopes.
// tapOutlet is a bundled command (record between begin() and go()/sched()):
// it creates tap `tapID` (caller-chosen, unique) on outlet `outlet` of node
// `nodeID`. mode 0 = meter (peak/rms only), 1 = scope (peak/rms + a sample
// FIFO of channel 0). The outlet's element type must be f32. untap removes
// the tap and frees it.
// Each silo's RT tap table holds Silo::kMaxTaps taps; tapOutlet returns
// tzpl_errResourceLimit from go()/sched() when the target silo is full.
// `ownerKind`/`ownerSilo` tag the creator for bulk cleanup; the default
// (tapOwnerHost) is never swept by freeTapsByOwner's per-VM forms.
tzpl_SErr tapOutlet(i64 nodeID, int outlet, i64 tapID, int mode,
                    int ownerKind = tapOwnerHost, int ownerSilo = 0);
// Tap the master output bus -- post safety-limiter, post master gain, i.e.
// what the device plays. No node required, so this reaches signal that
// tapOutlet cannot (node 0 "Audio Out" has no outlets). Must be submitted to
// SILO 0: that silo's thread runs the post-limiter section. untap likewise.
// Limited to Engine::kMaxMasterTaps; returns tzpl_errResourceLimit past that.
tzpl_SErr tapMaster(i64 tapID, int mode,
                    int ownerKind = tapOwnerHost, int ownerSilo = 0);
// Must be submitted to the SAME silo the tap was installed on: the removal
// runs on that silo's RT thread, and freeing the slot from anywhere else
// would leave that silo's tap table holding a dangling pointer. Mismatches
// are rejected with tzpl_errSiloOutOfRange.
tzpl_SErr untap(i64 tapID);

// Remove every tap matching an owner filter, submitting one untap bundle per
// owning silo. Returns the number removed.
//
// This is NOT part of a bundle the caller is building -- it opens its own.
// Calling it with a bundle already open removes nothing and returns 0.
//
// `ownerKind` is a TapOwnerKind; tapOwnerAny matches everything, which is the
// "reset the world" form and will also drop taps the app owns (ui widgets,
// graph-view meters), leaving them reading silence until they are recreated.
// tapOwnerSiloVM additionally matches on `ownerSilo`.
int freeTapsByOwner(Engine* e, int ownerKind, int ownerSilo);

// Allocate a process-unique tapID. Use this rather than a private counter so
// independent features (ui widgets, the graph view) can never collide.
i64 allocTapID(Engine* e);

// ---------------------------------------------------------------------------
// Metering & monitoring
// ---------------------------------------------------------------------------

// Master output level, measured post-limiter and post-gain -- what the device
// actually plays. Always available: no tap, node or widget required. `ch` < 0
// asks for the summary across channels. All lock-free; callable from any
// thread. Note that with the safety limiter ENABLED these trail the node taps
// by one block (the limiter carries a block of latency).
int  masterChans(Engine* e);
f32  masterPeak(Engine* e, int ch);
f32  masterRms(Engine* e, int ch);
// Peak with a ~1.5s fall, so a reader polling at any rate sees the true
// maximum instead of whichever block it happened to sample.
f32  masterPeakHold(Engine* e, int ch);
// Monotone count of samples at or over full scale. Latch on a change rather
// than reading and clearing -- there may be several readers.
u32  masterClipCount(Engine* e);
// Clear that count (a monitor's clip indicator being reset). Narrower than
// resetEngineStats, which restarts the timing and dropout counters too.
void resetMasterClip(Engine* e);

struct SiloStatsSnap {
    int index = 0;
    u64 blockCount = 0;
    f64 lastMs = 0, avgMs = 0, maxMs = 0, mixWaitMs = 0;
    f64 loadPercent = 0;          // avgMs as a share of one block's budget
    int numTaps = 0;
    int toNrtDepth = 0, fromNrtDepth = 0, deadNodesDepth = 0;
    bool hasVM = false;
    // Monotone GC counters from the silo's attached VM; take deltas.
    u64 gcStepCount = 0, gcCycles = 0, gcRtStepCount = 0, gcRtMaxNanos = 0;
};

struct EngineStats {
    bool audioRunning = false;
    f64 sampleRate = 0;
    int bufferFrames = 0, channels = 0;
    u64 blockCount = 0;
    f64 blockBudgetMs = 0, blockLastMs = 0, blockAvgMs = 0, blockMaxMs = 0;
    f64 loadPercent = 0, loadPeakPercent = 0;
    u64 overBudgetCount = 0;
    // RT-counted: over-budget blocks, wrong-size blocks, escaped exceptions,
    // and device-reported under/overflows.
    u64 engineDropouts = 0;
    u64 badBlockSizeCount = 0, rtExceptionCount = 0;
    // Device-reported, polled from the backend. Kept separate from
    // engineDropouts: they measure different things, and deviceCpu includes
    // the backend's own per-block work, so it reads higher than loadPercent.
    // Counted from the last resetEngineStats: the driver's own counter is
    // free-running and cannot be zeroed, so this is a difference from the
    // value it held then.
    u64 deviceXruns = 0;
    f64 deviceCpu = 0;
    bool deviceTelemetry = false;
    u32 clipCount = 0;
    f32 limiterGain = 1.f;        // < 1 while the safety limiter is pulling down
    std::vector<SiloStatsSnap> silos;
};

// Snapshot everything under nrt_lock_ (the audio thread never takes it, so a
// GUI poll cannot block audio). Do not call with UIState::mtx held.
void getEngineStats(Engine* e, EngineStats& out);
// Restart every max-since-read and latched counter. blockCount and the GC
// counters stay monotone.
void resetEngineStats(Engine* e);

// Tap reads (any thread). Unknown tapIDs read as false / 0 / no samples.
bool tapExists(Engine* e, i64 tapID);
f32 tapPeak(Engine* e, i64 tapID);
f32 tapRms(Engine* e, i64 tapID);
// Channel count captured by the tap (scope frames are interleaved).
int tapChans(Engine* e, i64 tapID);
// Shape of the tapped outlet (all dims 0 for an unknown tap; the master
// bus taps as a row).
tzpl_Shape tapShape(Engine* e, i64 tapID);
// Drain up to maxSamples pending scope samples into dst; returns the count.
// Scope data is interleaved frames of tapChans() channels; drain in
// multiples of the channel count to keep frame alignment across drains.
int tapDrain(Engine* e, i64 tapID, f32* dst, int maxSamples);

// Real-time-safe tap reads, for a VM running on a silo's own RT thread.
//
// These take no lock and touch no map: the tap is resolved through `s`'s own
// RT tap table (Silo::rt_findTap), which is owned by the calling thread. That
// same thread publishes the values in processTaps, so there is no concurrency
// to guard against -- no torn multichannel read, and no chance of the slot
// being freed underneath the reader.
//
// The cost is scope: a silo sees only ITS OWN taps (silo 0 additionally sees
// master taps). A tap belonging to another silo reads as absent, exactly as
// an unknown tapID does. Cross-silo reads must use the locking forms above,
// from a non-RT thread.
//
// rtTapDrain has the same single-consumer requirement as tapDrain: give each
// consumer its own tap rather than sharing one, or the SPSC FIFO races.
bool rtTapExists(Silo* s, i64 tapID);
f32  rtTapPeak(Silo* s, i64 tapID);
f32  rtTapRms(Silo* s, i64 tapID);
int  rtTapChans(Silo* s, i64 tapID);
int  rtTapDrain(Silo* s, i64 tapID, f32* dst, int maxSamples);

// notes
tzpl_SErr allNotesOff(i64 nodeID);
// Panic: allNotesOff on every note-capable node in the target silo.
tzpl_SErr allNotesOffAll();
// Panic: drop every beat-scheduled command still pending in the target silo.
tzpl_SErr clearSched();
// Notes on voiced nodes (a "notes" input). The engine allocates a voice,
// splits the node at the onset (resetVoice) and writes the voice's row of
// `notes`: gate (column 0) and parameters (columns 1..), as steps at the
// bundle's sample. noteSetParams/Range change a sounding note's parameters,
// optionally ramping over rampTime seconds; parameter index i is column
// i + 1. A bundle whose noteSetParams changes an init-only note parameter
// (NoteParamDesc::initOnly) is refused with tzpl_errInitOnlyInput, and
// rtNoteSetParams returns it without changing anything.
tzpl_SErr noteOn(i64 nodeID, int noteID, int length, f32 const* paramValues);
tzpl_SErr noteOff(i64 nodeID, int noteID);
tzpl_SErr noteSetParams(i64 nodeID, int noteID, int n, tzpl_ParamPair const* params,
                        f64 rampTime = 0.);
tzpl_SErr noteSetParamRange(i64 nodeID, int noteID, int first, int length,
                            f32 const* values, f64 rampTime = 0.);

// The same, applied directly on a silo's RT thread at its current event time
// (silo tasks). No bundle, no allocation.
tzpl_SErr rtNoteOn(Silo* s, i64 nodeID, int noteID, int length, f32 const* params);
tzpl_SErr rtNoteOff(Silo* s, i64 nodeID, int noteID);
tzpl_SErr rtNoteSetParams(Silo* s, i64 nodeID, int noteID, int first, int length,
                          f32 const* values, f64 rampTime = 0.);

// buffers
tzpl_SErr resizeBuffer(i64 nodeID, i64 bufID, int numChannels, i64 length);
tzpl_SErr loadBuffer(i64 nodeID, i64 bufID, const char* path,
                     int channelOffset = 0, i64 frameOffset = 0, i64 numFrames = INT64_MAX);
tzpl_SErr replaceBuffer(i64 nodeID, i64 bufID, tzpl_Buffer* buffer);

// sample banks (see engine/src/tzpl_sample_bank.hpp for the zone spec).
// loadSampleBank builds the bank at record time -- files load and zones
// validate on the calling thread, so spec errors (tzpl_errBadSampleBank)
// return synchronously. Both require an active bundle, like buffers.
struct SampleBankZoneSpec;
tzpl_SErr loadSampleBank(i64 nodeID, i64 bankID,
                         std::span<SampleBankZoneSpec const> zones);
tzpl_SErr replaceSampleBank(i64 nodeID, i64 bankID, tzpl_SampleBank* bank);

inline bool isFloat(tzpl_ElemType e) {
    switch (e) {
        case tzpl_kF32 :
        case tzpl_kF64 :
            return true;
        default:
            return false;
    }
}

inline int elemSize(tzpl_ElemType e) {
    switch (e) {
        case tzpl_kI32 :
            return sizeof(i32);
        case tzpl_kF32 :
            return sizeof(f32);
        case tzpl_kI64 :
            return sizeof(i64);
        case tzpl_kF64 :
            return sizeof(f64);
    }
    return 0;
}

inline int calcByteSize(tzpl_SignalType const& t) {
    return tzpl_shapeChans(t.shape) * elemSize(t.elem);
}

}

#endif /* tzpl_client_interface_h */
