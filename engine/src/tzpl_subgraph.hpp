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
//  tzpl_subgraph.hpp
//  audio engine
//
//  Graph defs and subgraph nodes: a graph of nodes defined ahead of time and
//  run as one node of the outer graph (see GraphDefDesc in
//  tzpl_client_interface.hpp).
//
//  Definition (defineGraph, NRT) resolves the inner defs, checks every link,
//  and sorts the inner nodes -- the same depth-first walk and strongly
//  connected components as Silo::sortNodes, from the outlets -- so that
//  instantiating a subgraph is a linear pass and nothing about its inner
//  order is ever worked out on the audio thread.
//
//  A subgraph node is an ordinary Node whose synth runs the inner list. Its
//  inner nodes are hidden (nodeID -1), in no silo table and not in the
//  silo's sorted list. Neither edge of the subgraph copies samples:
//    - an inner input fed by an inlet copies the inlet's channel POINTERS
//      and flags when it renders (InPort::outerIn_), so the inner synth
//      reads the outer source's buffers, or the inlet's value stages;
//    - an outlet's port arrays ARE the inner output's (OutPort::borrowed_),
//      so an outer destination points straight at the inner synth's output.
//

#ifndef tzpl_subgraph_hpp
#define tzpl_subgraph_hpp

#include "tzpl_client_interface.hpp"
#include "tzpl_node.hpp"

namespace engine {

// A graph def, compiled. Node indices are positions in run order.
struct GraphDef {
    GraphDefDesc desc;   // as given; names in the NodeDefInfo point into it

    struct Inner {
        NodeDef* def;    // retained (refCount_) for the graph def's life
        int sccLen;      // > 0 on the first node of a cycle's group
        // The node's instantiation arguments (GraphDefDesc::nodeArgs).
        std::vector<GraphDefDesc::ArgRef> args;
    };
    std::vector<Inner> nodes;

    struct Link {
        int srcNode, srcPort, dstNode, dstPort;
        bool closesCycle;   // read a sample (or a block) late
    };
    std::vector<Link> links;

    struct Value { int node, port; std::vector<f64> values; };
    std::vector<Value> values;

    // `first`: the inlet takes its shape from this one.
    struct InletDst { int inlet, node, port; bool givesShape; };   // givesShape: the inlet's shape is this input's
    std::vector<InletDst> inletDsts;

    struct Outlet { int node, port; };
    std::vector<Outlet> outlets;

    int voicedNode = -1;   // the inner node behind the "notes" inlet

    // Buffer / bank k: the inner (node in run order, id) it is swapped into.
    struct Bind { int node; i64 id; };
    std::vector<std::vector<Bind>> bufBinds, bankBinds;
    std::vector<BufferInfo> bufInfos;
    std::vector<SampleBankInfo> bankInfos;

    // The graph def's own arguments (what NodeDefInfo::argDefs.args points
    // at), and whether any inner node is made with arguments.
    std::vector<tzpl_ArgDef> args;
    bool sizedNodes = false;

    // Storage the registered NodeDefInfo points at.
    std::vector<PortInfo> ins, outs;
    std::vector<char const*> tags;
};

// The shapes of a node of graph def `g` made with `args` (one per argument of
// the graph def, defaults filled in): `ins` / `outs` arrive holding the
// def's static shapes and are overwritten; `inner`, if given, gets each
// inner node's shape, in run order. Fails as newNode would: an inner def
// refuses its arguments, or a link's shapes no longer broadcast. NRT.
tzpl_SErr graphShapes(GraphDef const& g, std::span<i64 const> args,
                      std::vector<tzpl_Shape>& ins, std::vector<tzpl_Shape>& outs,
                      std::vector<NodeShape>* inner = nullptr, std::string* errMsg = nullptr);

// NRT, from Node's constructor (nrt_lock_ held): build the inner nodes of a
// subgraph node and wire both of its edges. Throws tzpl_SErr.
void buildSubgraph(Engine* e, Node* outer);

// Inner node k (run order) of a subgraph node, or nullptr. For tests and
// introspection; NRT only.
Node* subgraphInner(Node* outer, int k);

// Release a graph def and its references on its inner defs. Caller holds
// nrt_lock_.
void freeGraphDef(Engine* e, GraphDef* g);

}

#endif /* tzpl_subgraph_hpp */
