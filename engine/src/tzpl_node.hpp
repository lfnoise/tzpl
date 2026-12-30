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
//  tzpl_node.hpp
//  audio engine
//
//  Created by James McCartney on 7/16/25.
//
//  The graph data model of the block engine. Every port channel is its own
//  buffer of maxBlock samples. A synth sees, per port, a table of channel
//  pointers (tzpl_InPort / tzpl_OutPort); connecting an input points its
//  table straight at the source's channel buffers, broadcasting by pointer
//  remapping. An unconnected input channel holds a value stage (constant,
//  step, ramp, impulse) that the engine renders into the input's own buffer
//  before the node runs.
//

#ifndef tzpl_node_h
#define tzpl_node_h

#include "tzpl_client_interface.hpp"
#include "tzpl_hash.hpp"
#include "tzpl_shape.hpp"

namespace engine {

// Layout-identical to tzpl_PortDef, so plugin port arrays are used in place.
struct PortInfo
{
    const char* name;
    tzpl_SignalType type;
    int hasSpec = 0;
    tzpl_ControlSpec spec{};
};
static_assert(sizeof(PortInfo) == sizeof(tzpl_PortDef));

struct BufferInfo
{
    const char* name;
    tzpl_SignalType type;
    i64 bufID;
};

struct SampleBankInfo
{
    const char* name;
    i64 bankID;
};

// A value an input starts at when its node is made (newNode's initial
// values): `values` repeat cyclically over the port's channels.
struct InputInit {
    int port;
    std::vector<f64> values;
};
using InputInits = std::vector<InputInit>;

struct NodeDefInfo
{
    const char* name;
    tzpl_SynthFuns funs;
    int num_ins;
    int num_outs;
    PortInfo* ins;
    PortInfo* outs;
    int voiced = 0;
    int maxVoices = 0;
    const float* noteDefaults = nullptr;
    int num_buffers = 0;
    BufferInfo* buffers = nullptr;
    int num_tags = 0;
    const char** tags = nullptr;
    int num_banks = 0;
    SampleBankInfo* banks = nullptr;
    // From the optional plugin symbol "swapSampleBank".
    tzpl_SwapSampleBankFun swapSampleBank = nullptr;
    // From the optional plugin symbol "loadArgDefs": instantiation arguments
    // (num_args == 0: the def takes none). The ports above are then the
    // def's ports at its default arguments.
    tzpl_ArgDefList argDefs = {0, nullptr, nullptr, nullptr};
    // From the optional plugin symbol "loadNoteParamDefs" (voiced defs):
    // what each column of `notes` is, gate first. 0: not described.
    int num_noteParams = 0;
    tzpl_NoteParamDef const* noteParams = nullptr;

    // Is column `col` of `notes` (the gate is 0) init-only, fixed for
    // each note?
    bool noteColumnInitOnly(int col) const {
        for (int i = 0; i < num_noteParams; ++i) {
            tzpl_NoteParamDef const& p = noteParams[i];
            if (p.initOnly && col >= p.firstColumn && col < p.firstColumn + p.numColumns)
                return true;
        }
        return false;
    }
};

#if DEBUG_NODES
static int numNodesCreated = 0;
static int numNodesDeleted = 0;
#endif

//=============================================================================================
#pragma mark NODE DEF

struct GraphDef;

struct NodeDef {
    struct NodeDef* next_ = nullptr; // defs are stored in a hash table with separate chaining.
    NodeDefInfo info_;
    u64 hash_;

    void* dlHandle_ = nullptr;     // dlopen handle, nullptr for built-in defs
    int refCount_ = 0;             // number of live Nodes using this def
    bool superseded_ = false;      // true if a newer def with same name exists
    // A graph def (tzpl_subgraph.hpp): nodes of this def are subgraphs.
    // Owned; holds a reference on each inner def.
    GraphDef* graph_ = nullptr;

    NodeDef(NodeDefInfo const& info)
        : info_(info), hash_(hash64(info_.name, kHashStart))
    {}

    // Index of the input port named `name`, or -1.
    int inputIndex(char const* name) const;
};

void addNodeDef(Engine* e, NodeDefInfo const& info, void* dlHandle = nullptr,
                GraphDef* graph = nullptr);

// What one node of a def is made with: the arguments given to newNode, with
// defaults filled in, and the port shapes they give (resolveNodeShape).
struct NodeShape {
    std::vector<i64> args;      // one per argument of the def
    std::vector<tzpl_Shape> ins, outs;   // one per port
    // The def has "loadArgDefs": the plugin sizes the instance (its alloc).
    bool sized = false;
    // A voiced def without it: the node uses this many of the voices the
    // plugin was built for (0 = all). It is the def's one argument.
    int voices = 0;
};

// The most voices a node of this def can play at its default arguments: the
// rows of its `notes` input, capped by the def's maxVoices. 0 if not voiced.
int defVoiceCapacity(NodeDef const* def);

// Work out a node's arguments and port shapes. Missing trailing arguments
// take their defaults. Fails with errNotImplemented for more arguments than
// the def takes, errResourceLimit for one below 1 (or, for a fixed-size
// voiced def, above its voice count), or whatever the plugin's `shapes`
// returns for arguments it does not accept. NRT; allocates.
tzpl_SErr resolveNodeShape(NodeDef const* def, std::span<i64 const> args, NodeShape& out);
void releaseNodeDef(Engine* e, NodeDef* def);
// Newest def registered under `name` (superseded ones are behind it in the
// chain), or nullptr. Takes nrt_lock_.
NodeDef* getNodeDef(Engine* e, char const* name);

//=============================================================================================
#pragma mark PORTS

struct Node;
struct OutPort;
struct Silo;

// The value state of one input channel while it is not connected.
struct ChanStage {
    f64 value = 0.;        // the constant, or a running ramp's target
    // Ramp toward `value` (a crossfade between two constants).
    bool ramping = false;
    f64 rampFrom = 0.;
    f64 rampT0 = 0.;       // absolute fractional sample time
    i64 rampCount = 0;
    FadeCurve rampCurve = fadeLinear;
    // Pending impulse: `impulseValue` at absolute sample impulseAt only.
    i64 impulseAt = -1;
    f64 impulseValue = 0.;
    // Rendering of the current block.
    i64 stamp = -1;        // block start the fields below refer to
    int renderedTo = 0;    // samples [0, renderedTo) of the block are written
    bool touched = false;  // the buffer is not one value for this block
    bool dirty = true;     // the buffer must be refilled from sample 0
};

struct InPort {
    // Init Time: init only in NRT, read only in RT.
    Node* node_;
    int index_;
    tzpl_SignalType type_;
    int chans_ = 0;

    // Per-channel arrays (NRT-allocated, RT-written). chanPtrs_, isConst_
    // and version_ are what the synth sees through its tzpl_InPort.
    void** chanPtrs_ = nullptr;
    u8* isConst_ = nullptr;
    u32* version_ = nullptr;
    u32* ownVersion_ = nullptr;   // bumped by stage changes and (re)connects
    void** ownBufs_ = nullptr;    // the input's own buffers (value stages)
    ChanStage* stages_ = nullptr;
    int* srcMap_ = nullptr;       // source channel per channel, when connected
    // Channels whose stage needs rendering work this block or the next.
    int activeStages_ = 0;
    bool* stageActive_ = nullptr;

    OutPort* srcPort_ = nullptr;
    // Inside a subgraph (tzpl_subgraph.hpp): this input reads the subgraph
    // node's inlet. Each render copies that inlet's channel pointers and
    // flags through srcMap_, so the synth reads whatever the inlet reads --
    // an outer source's buffers, or the inlet's value stages -- directly.
    InPort* outerIn_ = nullptr;
    // The connection closes a cycle (MF): the input reads its own buffers,
    // which the silo fills from the source a sample (or a block) late.
    bool fbEdge_ = false;
    // doubly linked list of InPorts connected to same OutPort.
    InPort* prev_ = nullptr;
    InPort* next_ = nullptr;

    // Hidden mixer node for transparent fan-in. Non-null when 2+ sources
    // feed this port through an auto-created sum node.
    Node* mixerNode_ = nullptr;

    // ---- value stages (RT) ----
    // Write channel c's stage into its own buffer up to block offset `off`.
    void advance(Silo* s, int c, int off);
    // Step channel c to v at block offset off.
    void stepTo(Silo* s, int c, f64 v, int off);
    // Ramp channel c from its current value to v, starting at the absolute
    // fractional sample time t0 (at block offset off = first sample >= t0),
    // over `count` samples on `curve`.
    void rampTo(Silo* s, int c, f64 v, f64 t0, int off, i64 count, FadeCurve curve);
    // Value v at block offset off only; the channel's value otherwise.
    void impulse(Silo* s, int c, f64 v, int off);
    // The value channel c's stage holds at absolute time t (ramps evaluated).
    f64 valueAt(int c, f64 t) const;
    // Before the node runs: finish rendering this block, set isConst/version.
    void render(Silo* s, int n);
    // The input just became unconnected: point every channel back at its own
    // buffer and refill it.
    void restoreOwnBuffers();
    void markActive(int c) {
        if (!stageActive_[c]) { stageActive_[c] = true; ++activeStages_; }
    }
};

struct OutPort {
    // NRT: read only in RT.
    Node* node_;
    int index_;
    tzpl_SignalType type_;
    int chans_ = 0;

    // Per-channel buffers of maxBlock samples, and the producer's constness
    // report (see tzpl_OutPort).
    void** bufs_ = nullptr;
    u8* isConst_ = nullptr;
    u32* version_ = nullptr;
    // The three arrays above belong to an inner node's output (a subgraph
    // node's outlet *is* the inner output; see tzpl_subgraph.hpp).
    bool borrowed_ = false;

    InPort* dstList_ = nullptr; // list of InPorts connected to this OutPort.
};

//=============================================================================================
#pragma mark NODE

struct NodeLinks
{
    Node* prev = nullptr;
    Node* next = nullptr;
};

// A discrete event inside the current block (node splitting).
enum NodeEventKind : u8 {
    nodeEvStart,       // the node's first block starts here; output 0 before
    nodeEvFree,        // the node stops here; output 0 after
    nodeEvResetVoice,  // resetVoice(arg)
    nodeEvReset,       // reset()
};

struct NodeEvent {
    int offset;
    NodeEventKind kind;
    int arg;
};

struct NoteVoicer;

struct Node {
    // normal nodes created by user
    tzpl_SynthData* synth = nullptr;
    i64 nodeID;
    Silo* silo_ = nullptr;
    NodeLinks nrt_list;
    NodeLinks rt_list;
    Node* sorted_next = nullptr;
    u32 sortGen_ = 0;     // sort generation that last visited this node (RT)
    // Strongly connected components (MF), valid for sort generation sortGen_.
    int sccIndex_ = 0;
    int sccLow_ = 0;
    int finishSeq_ = 0;
    bool onStack_ = false;
    bool visiting_ = false;   // on the depth-first path
    Node* stackNext_ = nullptr;
    // In the sorted list: the first node of a cycle's group holds the
    // group's length (its members follow it); 0 elsewhere.
    int sccLen_ = 0;
    NodeDef* def;
    tzpl_SynthFuns funs = {0};
    std::vector<OutPort> outs;
    std::vector<InPort> ins;
    // What the synth sees (synth->ins / synth->outs point here).
    std::vector<tzpl_InPort> abiIns_;
    std::vector<tzpl_OutPort> abiOuts_;
    bool rt_active = false;
    // Which kind of hidden helper node this is, if any (see tzpl_mixer.hpp /
    // tzpl_xfader.hpp / tzpl_chanadapt.hpp). All of them have nodeID < 0, and
    // the connection code has to tell them apart.
    bool isMixer_ = false;
    bool isXFader_ = false;
    bool isAdapter_ = false;
    bool retiring_ = false; // hidden node is being reclaimed (retireAdapter,
                            // retireIfOrphaned, retireXFader)
    bool faderDone_ = false; // fader finished this block; retire after it

    // Discrete events in the current block, in time order.
    static constexpr int kMaxEvents = 64;
    NodeEvent events_[kMaxEvents];
    int numEvents_ = 0;
    i64 eventsStamp_ = -1;   // block start the events belong to
    bool started_ = false;   // has run (or been scheduled to start) a block
    bool freeing_ = false;   // a free event is pending in this block
    // runSpan state for the current block
    i64 spanStamp_ = -1;     // block start the span state belongs to
    int spanEv_ = 0;
    int spanN_ = 0;
    bool spanRunning_ = true;
    bool spanEvents_ = false;
    // Absolute sample time the outputs are written up to (exclusive): a
    // feedback input reads its source's previous sample only from a source
    // that has been running.
    i64 ranTo_ = -1;
    Node* pendingFreeNext_ = nullptr;

    // Voiced defs: the engine-side voice allocator and the `notes` input.
    NoteVoicer* voicer_ = nullptr;
    int notesPort_ = -1;
    // The arguments this node was made with (defaults filled in).
    std::vector<i64> args_;

    Node(Engine* e, Silo* silo, NodeDefInfo const& inInfo); // subnode
    // `shape`: from resolveNodeShape; nullptr for the def's default
    // arguments. `inits`: values the inputs start at in place of their
    // spec's init, written before the plugin's init runs, so an init-only
    // input reads them there. `runInit` false leaves init to the caller
    // (buildSubgraph runs its inner nodes' once their inputs are wired).
    // Throws a tzpl_SErr on failure.
    Node(Engine* e, Silo* silo, NodeDef* def, i64 nodeID, NodeShape const* shape = nullptr,
         InputInits const* inits = nullptr, bool runInit = true);
    ~Node();

    void init()   { if (funs.init)   { funs.init(synth); } }
    void uninit() { if (funs.uninit) { funs.uninit(synth); } }
    void reset()  { if (funs.reset)  { funs.reset(synth); } }

    // Queue a discrete event at block offset `off` of the current block.
    void addEvent(Silo* s, int off, NodeEventKind kind, int arg = 0);
    // Run samples [lo, hi) of the block: render the input stages, then
    // process. The silo runs a block in parts when graph edits split it.
    void runRange(Silo* s, int lo, int hi);
    // Process samples [lo, hi), split at this block's events in them. Calls
    // in a block go forward in time; they may skip samples (a node out of
    // the graph for part of the block), whose events still take effect.
    void runSpans(Silo* s, int lo, int hi);
    void beginSpans(Silo* s);
    void runSpan(int lo, int hi);
    // Zero samples [from, to) of every output.
    void zeroOutputs(int from, int to);

    int inputIndex(char const* name) const;

    // NRT, before the node is in the graph: make output k the same port as
    // `src` (an inner node's output) -- same buffers, same constness report.
    void borrowOutput(int k, OutPort const& src);

    // `shape`: the node's port shapes and arguments (nullptr: the def's own).
    tzpl_SynthData* setupSynth(Engine* e, NodeDefInfo const& info,
                               NodeShape const* shape = nullptr);
    // Free the synth, the port arrays and the voicer (the destructor, and a
    // constructor that throws part way).
    void releaseParts();
    // Enter / leave the silo's NRT table by ID (nodeID >= 0 only).
    void linkNRT();
    void unlinkNRT();
};

void deleteNodes(Node* node);

// Typed access to a synth's port channels, for the engine's own nodes.
template <typename T>
inline T const* inChan(tzpl_SynthData* synth, int port, int chan) {
    return static_cast<T const*>(synth->ins[port].chans[chan]);
}
template <typename T>
inline T* outChan(tzpl_SynthData* synth, int port, int chan) {
    return static_cast<T*>(synth->outs[port].chans[chan]);
}

// Write a constant into samples [from, to) of a buffer of element type elem.
void fillBuffer(void* buf, tzpl_ElemType elem, f64 v, int from, int to);

}

#endif /* tzpl_node_h */
