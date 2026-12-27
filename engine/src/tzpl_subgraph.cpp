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
//  tzpl_subgraph.cpp
//  audio engine
//
//  Graph defs and subgraph nodes. See tzpl_subgraph.hpp.
//

#include "tzpl_subgraph.hpp"
#include "tzpl_engine.hpp"
#include "tzpl_shape.hpp"
#include <algorithm>
#include <cstring>
#include <format>

namespace engine {

namespace {

//=============================================================================================
#pragma mark THE SUBGRAPH SYNTH

struct SubgraphData : tzpl_SynthData {
    std::vector<Node*> nodes;   // run order; chained through sorted_next
    Node* voiced = nullptr;
};

tzpl_SynthData* Subgraph_alloc(int32_t) { return new SubgraphData(); }

tzpl_SErr Subgraph_free(tzpl_SynthData* synth) {
    auto* sd = static_cast<SubgraphData*>(synth);
    for (Node* n : sd->nodes) delete n;
    delete sd;
    return tzpl_errNone;
}

// Each inner node was init'ed when built.
tzpl_SErr Subgraph_init(tzpl_SynthData*) { return tzpl_errNone; }

tzpl_SErr Subgraph_reset(tzpl_SynthData* synth) {
    auto* sd = static_cast<SubgraphData*>(synth);
    for (Node* n : sd->nodes) n->reset();
    return tzpl_errNone;
}

// The outer node's inputs were rendered just before this; the inner inputs
// they feed pick the pointers up as each inner node renders.
void Subgraph_process(tzpl_SynthData* synth, int32_t off, int32_t n) {
    auto* sd = static_cast<SubgraphData*>(synth);
    if (sd->nodes.empty()) return;
    Node* outer = reinterpret_cast<Node*>(synth->node);
    outer->silo_->runList(sd->nodes.front(), off, off + n);
}

tzpl_SErr Subgraph_resetVoice(tzpl_SynthData* synth, int32_t voice, int32_t off) {
    auto* sd = static_cast<SubgraphData*>(synth);
    Node* v = sd->voiced;
    if (!v || !v->funs.resetVoice) return tzpl_errNone;
    return v->funs.resetVoice(v->synth, voice, off);
}

// Buffer / bank `id` of the subgraph node goes into every inner store bound
// to it; they all hold the same one, so the one handed back stands for all.
// Runs on the RT thread (swap commands) and from ~Node (a null swap, before
// Subgraph_free deletes the inner nodes, whose own null swaps then free
// nothing).
template <class T, class Swap>
T* swapBound(tzpl_SynthData* synth, i64 id, T* x, std::vector<std::vector<GraphDef::Bind>> const& binds, Swap swap) {
    auto* sd = static_cast<SubgraphData*>(synth);
    if (id < 0 || id >= (i64)binds.size()) return x;   // not ours: hand it back to be freed
    T* old = nullptr;
    bool first = true;
    for (GraphDef::Bind const& b : binds[(usize)id]) {
        Node* n = sd->nodes[(usize)b.node];
        T* o = swap(n, b.id, x);
        if (first) old = o;
        first = false;
    }
    return first ? x : old;
}

GraphDef const& graphOf(tzpl_SynthData* synth) {
    return *reinterpret_cast<Node*>(synth->node)->def->graph_;
}

tzpl_Buffer* Subgraph_swapBuffer(tzpl_SynthData* synth, int64_t bufID, tzpl_Buffer* buf) {
    return swapBound(synth, bufID, buf, graphOf(synth).bufBinds, [](Node* n, i64 id, tzpl_Buffer* b) {
        return n->funs.swapBuffer(n->synth, id, b);
    });
}

tzpl_SampleBank* Subgraph_swapSampleBank(tzpl_SynthData* synth, int64_t bankID, tzpl_SampleBank* bank) {
    return swapBound(synth, bankID, bank, graphOf(synth).bankBinds, [](Node* n, i64 id, tzpl_SampleBank* b) {
        return n->def->info_.swapSampleBank(n->synth, id, b);
    });
}

//=============================================================================================
#pragma mark DEFINITION

// Depth first from the outlets through inputs, finding cycles as it goes:
// Silo::sortVisitNode over indices.
struct Sorter {
    int numNodes;
    std::vector<std::vector<int>> const& incoming;   // per node: link indices, by input port
    std::vector<GraphDefDesc::Link> const& links;

    std::vector<int> index, low, finish, stackNext;
    std::vector<u8> visited, onStack, visiting;
    std::vector<u8> closes;      // per link
    std::vector<int> order;      // run order (original indices)
    std::vector<int> sccLen;     // per position in `order`
    int counter = 0, finishCounter = 0;
    int stack = -1;

    Sorter(int n, std::vector<std::vector<int>> const& in, std::vector<GraphDefDesc::Link> const& l)
        : numNodes(n), incoming(in), links(l),
          index(n, 0), low(n, 0), finish(n, 0), stackNext(n, -1),
          visited(n, 0), onStack(n, 0), visiting(n, 0), closes(l.size(), 0)
    {}

    void visit(int node) {
        visited[node] = 1;
        index[node] = low[node] = ++counter;
        visiting[node] = 1;
        onStack[node] = 1;
        stackNext[node] = stack;
        stack = node;
        bool selfLoop = false;

        for (int li : incoming[node]) {
            int src = links[li].srcNode;
            if (!visited[src]) {
                visit(src);
                low[node] = std::min(low[node], low[src]);
            } else if (onStack[src]) {
                low[node] = std::min(low[node], index[src]);
                if (visiting[src]) closes[li] = 1;
                if (src == node) selfLoop = true;
            }
        }
        visiting[node] = 0;
        finish[node] = ++finishCounter;
        if (low[node] != index[node]) return;   // a member of an open cycle

        // The root of a component: pop it, its members in finish order.
        std::vector<int> members;
        for (;;) {
            int m = stack;
            stack = stackNext[m];
            onStack[m] = 0;
            members.push_back(m);
            if (m == node) break;
        }
        std::sort(members.begin(), members.end(), [&](int a, int b) { return finish[a] < finish[b]; });
        int len = (int)members.size();
        for (int k = 0; k < len; ++k) {
            order.push_back(members[k]);
            sccLen.push_back(k == 0 && (len > 1 || selfLoop) ? len : 0);
        }
    }
};

tzpl_SErr fail(std::string* errMsg, tzpl_SErr err, std::string msg) {
    if (errMsg) *errMsg = std::move(msg);
    return err;
}

} // namespace

Node* subgraphInner(Node* outer, int k) {
    if (!outer || !outer->def || !outer->def->graph_) return nullptr;
    auto* sd = static_cast<SubgraphData*>(outer->synth);
    return k >= 0 && k < (int)sd->nodes.size() ? sd->nodes[k] : nullptr;
}

void freeGraphDef(Engine* e, GraphDef* g) {
    for (GraphDef::Inner& n : g->nodes) releaseNodeDef(e, n.def);
    delete g;
}

// The arguments an inner node is made with, given the graph def's own.
// False if an expression does not come to an integer of at least 1.
static bool evalArgExpr(std::vector<GraphDefDesc::ArgOp> const& expr, std::span<i64 const> outer, i64& out) {
    using Op = GraphDefDesc::ArgOp;
    const i64 limit = i64(1) << 40;
    std::vector<i64> st;
    for (Op const& o : expr) {
        if (o.op == Op::Const) { st.push_back(o.v); continue; }
        if (o.op == Op::Arg) { st.push_back(outer[(usize)o.v]); continue; }
        i64 b = st.back(); st.pop_back();
        i64 a = st.back();
        i64 r = 0;
        switch (o.op) {
            case Op::Add: r = a + b; break;
            case Op::Mul: r = a * b; break;
            case Op::Div: if (b == 0 || a % b != 0) return false; r = a / b; break;
            case Op::Lcm: if (a < 1 || b < 1) return false; r = a / std::gcd(a, b) * b; break;
            case Op::CeilDiv: if (a < 0 || b < 1) return false; r = (a + b - 1) / b; break;
            default: return false;
        }
        if (r > limit || r < -limit) return false;
        st.back() = r;
    }
    out = st.back();
    return out >= 1;
}

// Is expr well formed over `numArgs` arguments (one value left, no underflow)?
static bool validArgExpr(std::vector<GraphDefDesc::ArgOp> const& expr, usize numArgs) {
    using Op = GraphDefDesc::ArgOp;
    int depth = 0;
    for (Op const& o : expr) {
        if (o.op == Op::Const) { ++depth; }
        else if (o.op == Op::Arg) { if (o.v < 0 || o.v >= (i64)numArgs) return false; ++depth; }
        else if (o.op >= Op::Add && o.op <= Op::CeilDiv) { if (depth < 2) return false; --depth; }
        else return false;
    }
    return depth == 1;
}

static bool innerArgs(std::vector<GraphDefDesc::ArgRef> const& refs, std::span<i64 const> outer, std::vector<i64>& out) {
    out.clear();
    for (GraphDefDesc::ArgRef const& r : refs) {
        i64 v = r.isRef ? outer[(usize)r.value] : r.value;
        if (!r.expr.empty() && !evalArgExpr(r.expr, outer, v)) return false;
        out.push_back(v);
    }
    return true;
}

// One inner node's shape. A fixed-size voiced def's `voices` (which limits
// the allocator of the node that owns the voicer) does not reach through a
// subgraph, whose voicer is the outer node's.
static tzpl_SErr innerShape(NodeDef const* def, std::vector<i64> const& args, NodeShape& out) {
    tzpl_SErr err = resolveNodeShape(def, args, out);
    if (err == tzpl_errNone && out.voices > 0) err = tzpl_errNotImplemented;
    return err;
}

tzpl_SErr graphShapes(GraphDef const& g, std::span<i64 const> args,
                      std::vector<tzpl_Shape>& ins, std::vector<tzpl_Shape>& outs,
                      std::vector<NodeShape>* innerOut, std::string* errMsg) {
    std::vector<NodeShape> local;
    std::vector<NodeShape>& inner = innerOut ? *innerOut : local;
    inner.assign(g.nodes.size(), NodeShape{});
    for (usize k = 0; k < g.nodes.size(); ++k) {
        std::vector<i64> ia;
        if (!innerArgs(g.nodes[k].args, args, ia))
            return fail(errMsg, tzpl_errChanMismatch, std::format("a size of inner node '{}' is not a whole number of at least 1 for these arguments",
                        g.nodes[k].def->info_.name));
        tzpl_SErr err = innerShape(g.nodes[k].def, ia, inner[k]);
        if (err != tzpl_errNone)
            return fail(errMsg, err, std::format("inner node '{}' refuses its arguments", g.nodes[k].def->info_.name));
    }
    for (GraphDef::Link const& l : g.links) {
        tzpl_Shape src = inner[l.srcNode].outs[l.srcPort], dst = inner[l.dstNode].ins[l.dstPort];
        if (!tzpl::broadcastsTo(src, dst))
            return fail(errMsg, tzpl_errChanMismatch, std::format("a link's shape {} does not broadcast to {}",
                        tzpl::shapeString(src), tzpl::shapeString(dst)));
    }
    for (GraphDef::InletDst const& t : g.inletDsts)
        if (t.givesShape) ins[t.inlet] = inner[t.node].ins[t.port];
    for (GraphDef::InletDst const& t : g.inletDsts) {
        tzpl_Shape dst = inner[t.node].ins[t.port];
        if (!tzpl::broadcastsTo(ins[t.inlet], dst))
            return fail(errMsg, tzpl_errChanMismatch, std::format("inlet {}: shape {} does not broadcast to {}",
                        t.inlet, tzpl::shapeString(ins[t.inlet]), tzpl::shapeString(dst)));
    }
    for (usize k = 0; k < g.outlets.size(); ++k) outs[k] = inner[g.outlets[k].node].outs[g.outlets[k].port];
    return tzpl_errNone;
}

tzpl_SErr defineGraph(Engine* e, GraphDefDesc const& d, std::string* errMsg) {
    int numNodes = (int)d.nodes.size();
    if (d.name.empty()) return fail(errMsg, tzpl_errInternal, "graph def has no name");
    if (numNodes == 0) return fail(errMsg, tzpl_errNodeNotFound, "graph def has no nodes");
    if (d.outlets.empty()) return fail(errMsg, tzpl_errOutputOutOfRange, "graph def has no outlets");

    // Resolve and retain the inner defs. Retained, they stay valid without
    // the lock; every failure below releases them.
    std::vector<NodeDef*> defs(numNodes, nullptr);
    {
        tzpl_SErr err = tzpl_errNone;
        std::string msg;
        for (int i = 0; i < numNodes && err == tzpl_errNone; ++i) {
            NodeDef* def = getNodeDef(e, d.nodes[i].c_str());
            if (!def) {
                err = tzpl_errNodeDefNotFound;
                msg = std::format("node {}: no def named '{}'", i, d.nodes[i]);
            } else if (def->graph_) {
                err = tzpl_errNotImplemented;
                msg = std::format("node {}: '{}' is a graph def (subgraphs nest one level)", i, d.nodes[i]);
            } else {
                defs[i] = def;
            }
        }
        if (err != tzpl_errNone) return fail(errMsg, err, msg);
        std::lock_guard<std::mutex> lck(e->nrt_lock_);
        for (NodeDef* def : defs) def->refCount_++;
    }
    auto release = [&] {
        std::lock_guard<std::mutex> lck(e->nrt_lock_);
        for (NodeDef* def : defs) releaseNodeDef(e, def);
    };
    auto bad = [&](tzpl_SErr err, std::string msg) {
        release();
        return fail(errMsg, err, std::move(msg));
    };

    // Instantiation arguments: the graph def's own, and each inner node's.
    for (GraphDefDesc::Arg const& a : d.args)
        if (a.name.empty() || a.init < 1) return bad(tzpl_errInternal, "an argument needs a name and a default of at least 1");
    std::vector<i64> defaults;
    for (GraphDefDesc::Arg const& a : d.args) defaults.push_back(a.init);
    std::vector<std::vector<GraphDefDesc::ArgRef>> nodeArgs(numNodes);
    for (GraphDefDesc::NodeArgs const& na : d.nodeArgs) {
        if (na.node < 0 || na.node >= numNodes) return bad(tzpl_errNodeNotFound, std::format("arguments for node {}: no such node", na.node));
        for (GraphDefDesc::ArgRef const& r : na.args) {
            if (r.expr.empty() && r.isRef && (r.value < 0 || r.value >= (i64)d.args.size()))
                return bad(tzpl_errInternal, std::format("node {}: no graph def argument {}", na.node, r.value));
            if (!r.expr.empty() && !validArgExpr(r.expr, d.args.size()))
                return bad(tzpl_errInternal, std::format("node {}: a size expression is malformed", na.node));
        }
        nodeArgs[na.node] = na.args;
    }
    // The inner ports at the default arguments: what the checks below, and
    // the def's static port table, are made from.
    std::vector<std::vector<PortInfo>> pins(numNodes), pouts(numNodes);
    for (int i = 0; i < numNodes; ++i) {
        NodeDefInfo const& info = defs[i]->info_;
        NodeShape sh;
        std::vector<i64> ia;
        if (!innerArgs(nodeArgs[i], defaults, ia))
            return bad(tzpl_errChanMismatch, std::format("node {}: a size of '{}' is not a whole number of at least 1 at the default arguments", i, d.nodes[i]));
        tzpl_SErr err = innerShape(defs[i], ia, sh);
        if (err != tzpl_errNone)
            return bad(err, std::format("node {}: '{}' refuses its arguments{}", i, d.nodes[i],
                       sh.voices > 0 ? " (a fixed-size voiced def cannot be limited inside a graph def)" : ""));
        pins[i].assign(info.ins, info.ins + info.num_ins);
        pouts[i].assign(info.outs, info.outs + info.num_outs);
        for (int k = 0; k < info.num_ins; ++k) pins[i][k].type.shape = sh.ins[k];
        for (int k = 0; k < info.num_outs; ++k) pouts[i][k].type.shape = sh.outs[k];
    }
    auto inPort = [&](int node, int port) -> PortInfo const* {
        if (node < 0 || node >= numNodes) return nullptr;
        return port >= 0 && port < (int)pins[node].size() ? &pins[node][port] : nullptr;
    };
    auto outPort = [&](int node, int port) -> PortInfo const* {
        if (node < 0 || node >= numNodes) return nullptr;
        return port >= 0 && port < (int)pouts[node].size() ? &pouts[node][port] : nullptr;
    };

    // What feeds each inner input: at most one of a link, an inlet, a value.
    std::vector<std::vector<u8>> fed(numNodes);
    for (int i = 0; i < numNodes; ++i) fed[i].assign(defs[i]->info_.num_ins, 0);
    auto claim = [&](int node, int port) {
        if (fed[node][port]) return false;
        fed[node][port] = 1;
        return true;
    };

    std::vector<std::vector<int>> incoming(numNodes);
    for (int li = 0; li < (int)d.links.size(); ++li) {
        GraphDefDesc::Link const& l = d.links[li];
        PortInfo const* src = outPort(l.srcNode, l.srcPort);
        PortInfo const* dst = inPort(l.dstNode, l.dstPort);
        if (!src) return bad(tzpl_errOutputOutOfRange, std::format("link {}: no output {} on node {}", li, l.srcPort, l.srcNode));
        if (!dst) return bad(tzpl_errInputOutOfRange, std::format("link {}: no input {} on node {}", li, l.dstPort, l.dstNode));
        if (src->type.elem != dst->type.elem)
            return bad(tzpl_errTypeMismatch, std::format("link {}: element types differ", li));
        if (!tzpl::broadcastsTo(src->type.shape, dst->type.shape))
            return bad(tzpl_errChanMismatch, std::format("link {}: shape {} does not broadcast to {}", li,
                       tzpl::shapeString(src->type.shape), tzpl::shapeString(dst->type.shape)));
        if (dst->type.rate == tzpl_initRate)
            return bad(tzpl_errInitOnlyInput, std::format("link {}: input {} ('{}') of node {} is init-only: "
                       "feed it from an inlet or a value", li, l.dstPort, dst->name, l.dstNode));
        if (!claim(l.dstNode, l.dstPort))
            return bad(tzpl_errAlreadyAdded, std::format("link {}: input {} of node {} already has a source "
                       "(sum with an explicit node)", li, l.dstPort, l.dstNode));
        incoming[l.dstNode].push_back(li);
    }
    for (auto& in : incoming)
        std::stable_sort(in.begin(), in.end(), [&](int a, int b) { return d.links[a].dstPort < d.links[b].dstPort; });

    auto g = std::make_unique<GraphDef>();
    g->desc = d;
    GraphDefDesc const& gd = g->desc;   // names below point into this copy

    // An inlet's type is that of one of the inputs it feeds, the one every
    // other broadcasts from (the narrowest), so one control can feed a mono
    // input and a stereo one. inletShapeDst[k] is its index in dsts.
    std::vector<int> inletShapeDst(gd.inlets.size(), 0);
    for (int k = 0; k < (int)gd.inlets.size(); ++k) {
        GraphDefDesc::Inlet const& in = gd.inlets[k];
        if (in.dsts.empty()) return bad(tzpl_errInputOutOfRange, std::format("inlet '{}' feeds nothing", in.name));
        std::vector<PortInfo const*> dsts;
        for (GraphDefDesc::Dst const& t : in.dsts) {
            PortInfo const* dst = inPort(t.node, t.port);
            if (!dst) return bad(tzpl_errInputOutOfRange, std::format("inlet '{}': no input {} on node {}", in.name, t.port, t.node));
            PortInfo const* first = dsts.empty() ? dst : dsts[0];
            if (first->type.elem != dst->type.elem)
                return bad(tzpl_errTypeMismatch, std::format("inlet '{}': element types differ", in.name));
            // The inlet is init-only when what it feeds is, so it cannot
            // feed both kinds.
            if ((first->type.rate == tzpl_initRate) != (dst->type.rate == tzpl_initRate))
                return bad(tzpl_errInitOnlyInput, std::format("inlet '{}' feeds both init-only and other inputs", in.name));
            if (!claim(t.node, t.port))
                return bad(tzpl_errAlreadyAdded, std::format("inlet '{}': input {} of node {} already has a source",
                           in.name, t.port, t.node));
            dsts.push_back(dst);
        }
        int ref = -1;
        for (int i = 0; i < (int)dsts.size() && ref < 0; ++i) {
            bool all = true;
            for (PortInfo const* d : dsts) all = all && tzpl::broadcastsTo(dsts[i]->type.shape, d->type.shape);
            if (all) ref = i;
        }
        if (ref < 0) {
            std::string shapes;
            for (PortInfo const* d : dsts) shapes += (shapes.empty() ? "" : ", ") + tzpl::shapeString(d->type.shape);
            return bad(tzpl_errChanMismatch, std::format("inlet '{}': the inputs it feeds have shapes {}, and none "
                       "broadcasts to all the others", in.name, shapes));
        }
        inletShapeDst[k] = ref;
        PortInfo pi{in.name.c_str(), dsts[ref]->type, dsts[ref]->hasSpec, dsts[ref]->spec};
        if (in.hasSpec) { pi.hasSpec = 1; pi.spec = in.spec; }
        g->ins.push_back(pi);
    }
    for (GraphDefDesc::Value const& v : gd.values) {
        if (!inPort(v.node, v.port)) return bad(tzpl_errInputOutOfRange, std::format("value: no input {} on node {}", v.port, v.node));
        if (v.values.empty()) return bad(tzpl_errInternal, std::format("value for input {} of node {} is empty", v.port, v.node));
        if (!claim(v.node, v.port))
            return bad(tzpl_errAlreadyAdded, std::format("value: input {} of node {} already has a source", v.port, v.node));
    }
    for (GraphDefDesc::Outlet const& o : gd.outlets) {
        PortInfo const* src = outPort(o.node, o.port);
        if (!src) return bad(tzpl_errOutputOutOfRange, std::format("outlet '{}': no output {} on node {}", o.name, o.port, o.node));
        g->outs.push_back(PortInfo{o.name.c_str(), src->type});
    }

    // Buffers and banks: each bind names a store the inner def has; a
    // buffer's binds agree on its type.
    for (int k = 0; k < (int)gd.buffers.size(); ++k) {
        GraphDefDesc::Store const& st = gd.buffers[k];
        BufferInfo const* first = nullptr;
        for (GraphDefDesc::Bind const& b : st.binds) {
            if (b.node < 0 || b.node >= numNodes)
                return bad(tzpl_errNodeNotFound, std::format("buffer '{}': no node {}", st.name, b.node));
            NodeDefInfo const& info = defs[b.node]->info_;
            BufferInfo const* bi = nullptr;
            for (int i = 0; i < info.num_buffers; ++i)
                if (info.buffers[i].bufID == b.id) bi = &info.buffers[i];
            if (!bi || !info.funs.swapBuffer)
                return bad(tzpl_errControlNotFound, std::format("buffer '{}': node {} ('{}') has no buffer {}",
                           st.name, b.node, gd.nodes[b.node], b.id));
            if (!first) first = bi;
            if (bi->type.elem != first->type.elem)
                return bad(tzpl_errTypeMismatch, std::format("buffer '{}': the buffers bound to it differ in type", st.name));
        }
        tzpl_SignalType type{};
        if (first) type = first->type;
        g->bufInfos.push_back(BufferInfo{st.name.c_str(), type, k});
    }
    for (int k = 0; k < (int)gd.banks.size(); ++k) {
        GraphDefDesc::Store const& st = gd.banks[k];
        for (GraphDefDesc::Bind const& b : st.binds) {
            if (b.node < 0 || b.node >= numNodes)
                return bad(tzpl_errNodeNotFound, std::format("sample bank '{}': no node {}", st.name, b.node));
            NodeDefInfo const& info = defs[b.node]->info_;
            bool has = false;
            for (int i = 0; i < info.num_banks; ++i) has = has || info.banks[i].bankID == b.id;
            if (!has || !info.swapSampleBank)
                return bad(tzpl_errControlNotFound, std::format("sample bank '{}': node {} ('{}') has no sample bank {}",
                           st.name, b.node, gd.nodes[b.node], b.id));
        }
        g->bankInfos.push_back(SampleBankInfo{st.name.c_str(), k});
    }

    // Sort from the outlets, in order.
    Sorter sorter(numNodes, incoming, gd.links);
    for (GraphDefDesc::Outlet const& o : gd.outlets)
        if (!sorter.visited[o.node]) sorter.visit(o.node);

    std::vector<int> pos(numNodes, -1);   // original index -> run position
    for (int k = 0; k < (int)sorter.order.size(); ++k) pos[sorter.order[k]] = k;
    for (int i = 0; i < numNodes; ++i) {
        if (pos[i] < 0)
            fprintf(stderr, "*** WARNING: graph def '%s': node %d ('%s') reaches no outlet; dropped\n",
                    gd.name.c_str(), i, gd.nodes[i].c_str());
    }

    for (int k = 0; k < (int)sorter.order.size(); ++k)
        g->nodes.push_back({defs[sorter.order[k]], sorter.sccLen[k], nodeArgs[sorter.order[k]]});
    for (GraphDef::Inner const& in : g->nodes) g->sizedNodes = g->sizedNodes || !in.args.empty();
    for (GraphDefDesc::Arg const& a : gd.args) g->args.push_back({a.name.c_str(), a.init});
    for (int li = 0; li < (int)gd.links.size(); ++li) {
        GraphDefDesc::Link const& l = gd.links[li];
        if (pos[l.dstNode] < 0) continue;   // (its source may still be live)
        g->links.push_back({pos[l.srcNode], l.srcPort, pos[l.dstNode], l.dstPort, sorter.closes[li] != 0});
    }
    for (GraphDefDesc::Value const& v : gd.values)
        if (pos[v.node] >= 0) g->values.push_back({pos[v.node], v.port, v.values});
    // The input that gives each inlet its shape at a node's sizes: the one
    // chosen above, or, if its node was dropped, the first that is left.
    for (int k = 0; k < (int)gd.inlets.size(); ++k) {
        auto const& dsts = gd.inlets[k].dsts;
        int shapeDst = pos[dsts[(usize)inletShapeDst[k]].node] >= 0 ? inletShapeDst[k] : -1;
        for (int i = 0; i < (int)dsts.size(); ++i) {
            if (pos[dsts[(usize)i].node] < 0) continue;
            if (shapeDst < 0) shapeDst = i;
            g->inletDsts.push_back({k, pos[dsts[(usize)i].node], dsts[(usize)i].port, i == shapeDst});
        }
    }
    for (GraphDefDesc::Outlet const& o : gd.outlets) g->outlets.push_back({pos[o.node], o.port});
    auto binds = [&](std::vector<GraphDefDesc::Store> const& stores) {
        std::vector<std::vector<GraphDef::Bind>> out;
        for (GraphDefDesc::Store const& st : stores) {
            out.emplace_back();
            for (GraphDefDesc::Bind const& b : st.binds)
                if (pos[b.node] >= 0) out.back().push_back({pos[b.node], b.id});
        }
        return out;
    };
    g->bufBinds = binds(gd.buffers);
    g->bankBinds = binds(gd.banks);

    NodeDefInfo info{};
    info.name = gd.name.c_str();
    info.funs.alloc = Subgraph_alloc;
    info.funs.free = Subgraph_free;
    info.funs.init = Subgraph_init;
    info.funs.reset = Subgraph_reset;
    info.funs.process = Subgraph_process;
    info.num_ins = (int)g->ins.size();
    info.num_outs = (int)g->outs.size();
    info.ins = g->ins.data();
    info.outs = g->outs.data();
    // A graph def's arguments have no plugin functions behind them:
    // resolveNodeShape asks graphShapes, and the inner nodes size themselves.
    if (!g->args.empty()) info.argDefs = {(int)g->args.size(), g->args.data(), nullptr, nullptr};

    // Voiced: the "notes" inlet feeds exactly the notes input of a voiced def.
    for (int k = 0; k < (int)gd.inlets.size(); ++k) {
        GraphDefDesc::Inlet const& in = gd.inlets[k];
        if (in.name != "notes" || in.dsts.size() != 1 || pos[in.dsts[0].node] < 0) continue;
        NodeDef* vd = defs[in.dsts[0].node];
        if (!vd->info_.voiced || vd->inputIndex("notes") != in.dsts[0].port) continue;
        g->voicedNode = pos[in.dsts[0].node];
        info.voiced = 1;
        info.maxVoices = vd->info_.maxVoices;
        info.noteDefaults = vd->info_.noteDefaults;
        info.num_noteParams = vd->info_.num_noteParams;
        info.noteParams = vd->info_.noteParams;
        info.funs.resetVoice = Subgraph_resetVoice;
    }

    if (!g->bufInfos.empty()) {
        info.num_buffers = (int)g->bufInfos.size();
        info.buffers = g->bufInfos.data();
        info.funs.swapBuffer = Subgraph_swapBuffer;
    }
    if (!g->bankInfos.empty()) {
        info.num_banks = (int)g->bankInfos.size();
        info.banks = g->bankInfos.data();
        info.swapSampleBank = Subgraph_swapSampleBank;
    }

    for (std::string const& t : gd.tags) g->tags.push_back(t.c_str());
    info.num_tags = (int)g->tags.size();
    info.tags = g->tags.data();

    // Dropped nodes' defs are not part of the graph def.
    {
        std::lock_guard<std::mutex> lck(e->nrt_lock_);
        for (int i = 0; i < numNodes; ++i)
            if (pos[i] < 0) releaseNodeDef(e, defs[i]);
    }

    addNodeDef(e, info, nullptr, g.release());
    e->graphGeneration_.fetch_add(1, std::memory_order_release);
    return tzpl_errNone;
}

//=============================================================================================
#pragma mark INSTANTIATION

void buildSubgraph(Engine* e, Node* outer) {
    GraphDef const& g = *outer->def->graph_;
    auto* sd = static_cast<SubgraphData*>(outer->synth);
    int maxBlock = outer->synth->maxBlock;

    try {
        // Inner nodes made with arguments: work out each one's shape from
        // the outer node's. (applyNewNode already checked they resolve.)
        std::vector<NodeShape> shapes;
        if (g.sizedNodes) {
            std::vector<tzpl_Shape> ins, outs;
            for (InPort const& p : outer->ins) ins.push_back(p.type_.shape);
            for (OutPort const& p : outer->outs) outs.push_back(p.type_.shape);
            tzpl_SErr err = graphShapes(g, outer->args_, ins, outs, &shapes);
            if (err != tzpl_errNone) throw err;
        }
        sd->nodes.reserve(g.nodes.size());
        for (usize k = 0; k < g.nodes.size(); ++k) {
            GraphDef::Inner const& in = g.nodes[k];
            // init runs below, once the node's inputs are wired
            Node* n = new Node(e, outer->silo_, in.def, -1, g.sizedNodes ? &shapes[k] : nullptr,
                               nullptr, false);
            n->started_ = true;   // runs whenever the subgraph node does
            n->sccLen_ = in.sccLen;
            if (!sd->nodes.empty()) sd->nodes.back()->sorted_next = n;
            sd->nodes.push_back(n);
        }
    } catch (...) {
        for (Node* n : sd->nodes) delete n;
        sd->nodes.clear();
        throw;
    }
    if (g.voicedNode >= 0) sd->voiced = sd->nodes[g.voicedNode];

    for (GraphDef::Value const& v : g.values) {
        InPort& p = sd->nodes[v.node]->ins[v.port];
        for (int c = 0; c < p.chans_; ++c) {
            f64 x = v.values[(usize)c % v.values.size()];
            p.stages_[c].value = x;
            fillBuffer(p.ownBufs_[c], p.type_.elem, x, 0, maxBlock);
        }
    }

    // Inlets: the inner input follows the outer one (see InPort::render).
    for (GraphDef::InletDst const& t : g.inletDsts) {
        InPort& o = outer->ins[t.inlet];
        InPort& p = sd->nodes[t.node]->ins[t.port];
        p.outerIn_ = &o;
        for (int w = 0; w < p.chans_; ++w) {
            int j = tzpl::broadcastChannel(o.type_.shape, p.type_.shape, w);
            p.srcMap_[w] = j;
            p.chanPtrs_[w] = o.chanPtrs_[j];
            p.isConst_[w] = o.isConst_[j];
            p.version_[w] = o.version_[j];
        }
    }

    // Outlets: the outer port is the inner one.
    for (int k = 0; k < (int)g.outlets.size(); ++k)
        outer->borrowOutput(k, sd->nodes[g.outlets[k].node]->outs[g.outlets[k].port]);

    // Now each inner node sees its fixed values and, through the inlets, the
    // outer node's initial values, which its init reads. An input fed by an
    // inner connection is not wired yet, so init sees its default, as a
    // top-level node's init does before any connect.
    for (Node* n : sd->nodes) n->init();

    // Inner connections: fixed for the node's life, so set once, here. One
    // that closes a cycle reads its own buffers, which the silo fills from
    // the source a sample (or a block) late.
    for (GraphDef::Link const& l : g.links) {
        OutPort& src = sd->nodes[l.srcNode]->outs[l.srcPort];
        InPort& dst = sd->nodes[l.dstNode]->ins[l.dstPort];
        dst.srcPort_ = &src;
        dst.fbEdge_ = l.closesCycle;
        for (int w = 0; w < dst.chans_; ++w) {
            int j = tzpl::broadcastChannel(src.type_.shape, dst.type_.shape, w);
            dst.srcMap_[w] = j;
            if (l.closesCycle) fillBuffer(dst.ownBufs_[w], dst.type_.elem, 0., 0, maxBlock);
            dst.chanPtrs_[w] = l.closesCycle ? dst.ownBufs_[w] : src.bufs_[j];
            ++dst.ownVersion_[w];
        }
    }
}

}
