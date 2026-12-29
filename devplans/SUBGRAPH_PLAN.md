# Subgraph nodes + precompiled ugen library

## Context

On iOS and the web there is no C++ compiler at run time, so `defSynth` (synthc -> clang -> dlopen)
cannot work. Those platforms must run from a library of precompiled plugins. To keep
SuperCollider-style flexibility there, the library has to include individual unit generators as
plugins, and the engine has to be able to run a predefined graph of them as one node: defined
ahead of time, sorted at definition time, instantiated all at once, patched at the top level like
any other node, with no extra copy at the boundary.

**The library is not only for those platforms.** It is part of every build, and synths can
always be made from precompiled ugens with `defGraph`, compiler or not. A compiler adds one
thing: making new plugins with `defSynth`. So two things are independent:

| | Compiler | No compiler |
|---|---|---|
| Play a linked-in def | yes | yes |
| `defGraph` from registered defs | yes | yes |
| `defSynth` of a new graph | yes | no |

`TZPL_NO_COMPILER` controls only the last row. The code already works this way (static plugins
are registered on every engine whatever that option says), but the default build links none in;
milestone 4 changes that.

## Feasibility: yes

Nothing in the engine has groups or subgraphs today, but the block engine's design makes this a
contained change. No plugin ABI change is needed.

- A plugin never holds buffer pointers. It holds a pointer to its port's channel-pointer *table*
  (`tzpl_InPort{chans, isConst, version}`) and re-reads it on every `process` call. Connections
  only rewrite table entries (`Silo::connect`, `engine/src/tzpl_silo.cpp:488`).
- **Outer -> inner, no copy.** Before the inner nodes run, each boundary input copies the
  subgraph inlet's channel *pointers* and const/version flags into its own table. That is the
  same per-channel bookkeeping `InPort::render` already does for every connected input
  (`tzpl_node.cpp:178`). The inner plugin then reads the outer source's buffers directly. All
  outer behaviour on the inlet (connect, unlink, mixers, xfaders, value stages, feedback edges)
  is picked up for free, because it all acts on the inlet's table.
- **Inner -> outer, no copy.** The subgraph node's `OutPort` arrays (`bufs_`, `isConst_`,
  `version_`) *are* the producing inner node's arrays. An outer `connect` copies those pointers,
  so the destination reads the inner plugin's output buffer directly.
- **Sort at definition time.** Inner nodes never enter the silo's node tables or its sorted list.
  The outer sort sees one node. The inner order is a fixed array.
- Node start/free splits, mid-block graph edits (`runToEdit`), `replaceNode`, crossfades, taps on
  the subgraph's outlets, and the app's topology shadow all work unchanged, because they act on
  the outer `Node`.

Known costs, all inherent to the ugen-node model rather than to nesting:

- No fusion across ugens. Each inner node is an indirect call and a 64-sample buffer pass.
- A feedback loop between inner nodes runs a sample at a time (or a block late in `block` mode).
- An outer feedback cycle through a subgraph runs the whole subgraph a sample at a time.
- Port shapes are fixed per node: the ugen library's defs take their width as an instantiation
  argument.

## Design

### Engine: graph defs and subgraph nodes

New files `engine/src/tzpl_subgraph.hpp/.cpp`, modelled on `tzpl_mixer.cpp`.

**Definition (NRT, once).** `defineGraph(Engine*, GraphDefDesc const&)` in
`tzpl_client_interface`. The description is: a name; inner nodes (def name each); inner links
(src node/port -> dst node/port); fixed values for inner inputs; inlets (name, optional
spec override, list of inner inputs they feed); outlets (name, inner output).

It validates and precomputes:

- Resolves each inner def name to a `NodeDef*` and retains it, so a later redefinition of a ugen
  does not change an existing graph def (same supersede/refcount rule as `addNodeDef`,
  `tzpl_node.cpp:557`).
- Type-checks links with `connectableTypes` / `broadcastsTo` and precomputes each link's
  `srcMap` with `tzpl::broadcastChannel`. Rejects: a second source into one inner input (the
  language layer emits an explicit `+` node), a link that would need a fold adapter, nested
  graph defs (one level only), an outlet fed straight from an inlet.
- Sorts: depth-first from the outlets with Tarjan's components, the same algorithm as
  `Silo::sortVisitNode` (`tzpl_silo.cpp:751`) but over indices. Stores the order, cycle group
  lengths, and which links close a cycle. Inner nodes not reachable from an outlet are dropped
  with a warning.
- Synthesizes a `NodeDefInfo` (exposed ports only; an inlet takes the type and spec of the first
  inner input it feeds) and registers it through `addNodeDef` under the graph def's name, with a
  `graph_` pointer on the `NodeDef`. So `newNode`, `getDefDesc`, `listSynthDefs`, the plugin
  browser and the graph view treat it as an ordinary def.

**Instantiation (NRT, in `applyNewNode`).** `Node(Engine*, Silo*, NodeDef*, nodeID)` branches
when `def->graph_` is set:

- Builds the outer node's ports from the synthesized info. Its `synth` is a
  `SubgraphData : tzpl_SynthData` holding the inner node array and the boundary tables.
- Builds each inner node as a hidden node (`nodeID == -1`, `started_ = true`), holding a
  reference to its def so buffers and banks are released correctly in `~Node`.
- Applies the precomputed links: sets `srcPort_`, `srcMap_`, `chanPtrs_`, `fbEdge_` and chains
  the nodes through `sorted_next` with `sccLen_` on each cycle's first node.
- Applies fixed input values (stage value + buffer fill, as `setupSynth` does for `spec.init`).
- Aliases each outlet: the outer `OutPort` takes the inner port's arrays, marked `borrowed_`
  (new flag on `OutPort`; `~Node` skips freeing borrowed arrays). `abiOuts_` is updated to match.

**Running (RT).** `Subgraph_process(synth, off, n)` runs the inner list over `[off, off+n)`
with the silo's own loop: `Silo::runNodes(lo, hi)` became `runList(Node* head, lo, hi)`, which
handles plain nodes (`runRange`) and cycle groups (`runCycle`). An inner input fed by an inlet
has `InPort::outerIn_` set; its `render` copies the inlet's channel pointers, `isConst` and
`version` (through `srcMap_`, so an inlet can broadcast into a wider inner input).

Other function-table entries: `reset` resets every inner node; `resetVoice` forwards to the one
voiced inner node; `free` deletes the inner nodes (runs on the NRT side, as for any node).

**Voices.** A graph def may expose one voiced inner node's `notes` input as its own `notes`
inlet. The synthesized def copies `voiced` / `maxVoices` / `noteDefaults`, so the engine voicer
lives on the outer node and `noteOn` / `playNote` work by the subgraph's node ID.

**Not in the first version:** editing inside an instance, addressing inner nodes (set/tap),
inner fan-in mixers, per-channel routing between inner nodes (it is nearly free here and would
give SC-style multichannel expansion from mono ugens; a good follow-on).

**Buffers and banks** (built 2026-12-26). A graph def has buffers and sample banks of its own
(`GraphDefDesc::buffers` / `banks`, numbered like a plugin's), each bound to inner stores; the
subgraph node's swap puts the same one into each, and it is freed once. In the language:
`buffer(name)` / `sampleBank(name)` and `bind` (graphdef.x); the library has `u_osc` and
`u_bufRd` / `L` / `N`, and graphugens `osc(b, fm, pm)` and `vread(b, index, interp)`. Test:
`run_graphdef_buffers_test.sh`, and the probe plugin case in `test_block_engine`.

### Static plugin registry (no dlopen, no compiler)

- synthc "static mode" (`lang/modules/synthc/codegen.x`, the `genLoad*` functions and preamble
  around :6339-6625): emit `<name>_load`, `<name>_loadBufferDefs`, `<name>_loadTags`,
  `<name>_sharedInput` and so on, in place of the seven fixed `extern "C"` names. Everything
  else in generated code is already name-prefixed.
- A batch script (pattern: `integration-tests/scripts/fx_compile_all.x`, `compile.x:dumpCorpus`)
  calls `compileToCpp` for each library def, writes the `.cpp` files, and emits
  `tzpl_static_plugins.cpp` with a table of entry points.
- `registerStaticPlugins(Engine*)` in `tzpl_client_interface.cpp`: per entry run
  `validSynthDefArrays`, point the shared-input slot at the engine table (today only done when
  `dlHandle` is non-null, :632), call `addSynthDef(e, def, nullptr, ...)`. Called next to
  `registerBuiltinDefs` (`app/src/main.cpp:411`, `:818`).
- CMake option `TZPL_STATIC_PLUGINS` builds the generated sources with the flags from
  `compileFlags()` (`bridge/src/tzpl_synth_build.cpp:191`). `TZPL_NO_COMPILER` guards the
  dlopen / clang paths; with it set, `defSynth` resolves a name already registered or fails
  with a clear error.

### Ugen plugin library

- `lang/modules/ugenlib/manifest.x`: one entry per ugen: its name, its input ports in order
  (a plain inlet, or a control with its `ControlSpec`), its outlet names, and a body that applies
  the ugen to the inputs. Still to come: arguments frozen per variant (interpolation kind, table
  sizes). Init-time inputs are built (2026-12-25): synthdef's `initControl` is an input read
  once, when the node is made, from `newNode`'s initial values (`tzpl_initRate` on the port;
  setting or connecting it later refuses the bundle), so `maxDelayTime` and initial phases can
  be ports of library defs. A graph def's inlet feeding one is init-only too; inner nodes run
  their init with their inputs from inlets and values in place. Test: `run_init_only_test.sh`.
  The manifest's third port kind, `initPort`, is built with `initControl` (2026-12-26).
- `lang/modules/ugenlib/gen.x` wraps each entry in a graph function (`inlet` / `control` ->
  ugen -> `outlet`) and defines it with `defSynth`, so the same run compiles and loads the
  library or, with `TZPL_STATIC_PLUGIN_OUT`, exports it.
- One def per ugen, `u_<name>` (`u_lpf`), not a def per width: every port is `chans` channels
  wide, an instantiation argument (default 1), with bodies made for 1 and 2 channels and the
  general body for other counts. The engine broadcasts a narrower source into a wider input, so
  a 1-channel frequency feeds a 2-channel filter.
- Built (2026-12-21), the first slice: the f32 unary and binary ops (36 and 11) and the 18
  filters of `filters.x`, 65 defs. `integration-tests/run_ugenlib_test.sh` checks every def's
  ports against the manifest and plays graph defs patched from library defs (at 1, 2 and 3
  channels) against the same expressions fused into one def: equal sample for sample.
- Built (2026-12-26): the delays, 15 defs. `combn`/`alpasn`/`delayn` (delay time init-only)
  and, for each of linear, cubic, lagrange and sinc, `comb`/`alpas`/`delay` + `l`, `c`,
  `Lagrange`, `Sinc`, with `maxDelayTime` init-only and the delay and decay times controls.
  `common_ugens.x` has no general `delay(x, delayTime, maxDelayTime, interp)` yet; the wrapper
  module adds it (a module function named `delay` does not hide the language's `delay`: they
  differ in arguments).
- Built (2026-12-26): the rest of the coverage, 477 defs in all. `ugenlib/ugens.x` is
  generated by `tools/ugenlib/gen_manifest.py` from the signatures of `common_ugens.x`,
  `effects.x` and `instruments.x` (364 ugens) plus the whole defs (27 `fx*`, 6 instruments);
  the test fails while it is stale. Rules (in the generator): the first argument is an inlet
  unless it is a parameter by nature, a later `S` is an inlet, the rest are controls with
  specs from a table (init = the function's default), maximum delays are init-only, `Float` /
  `Int` / `AsConstantSignal` parameters keep their defaults, overloads with other parameters
  are `<name>_<count>`. Outputs may be wider than `chans` (stereo effects: 2 x chans). Left
  out: buffers, banks, functions as arguments, `seq`/`iseq`. Defining the library takes about
  3 minutes.
- Coverage: the ~50 unary and 28 binary primitive ops as generic nodes; the signal-typed ugens
  of `common_ugens.x` and `filters.x`; the `effects.x` ugen layer. Whole defs for what cannot be
  a single node: the 27 `fx*` effects, the 6 instrument factories, anything built on `voicer`,
  `if_` / `for_`, `chain`, `pull`, `spectralChain`.
- A wider source into a narrower input makes the engine insert a fold node that sums, so the
  language layer must pick the matching width (the `chans` a node is made with) or reject,
  never fold silently.
- Constant inputs cost little: generated plugins already skip parameter-only work when an
  input's `isConst` / `version` is unchanged. Between library nodes this needs the source to
  flag its constant outputs, which generated plugins do (2026-12-21); the input fed must be a
  control, with a spec, for what depends on it to be computed once.
- The interpolation kind is an argument of the wrapper (`comb`, `alpas`, `delay` with
  `interp`), not part of the name the author writes; each kind is its own def under an
  internal name.

### Language surface

- `bridge/modules/audio_engine.x` + `tzpl_audio_engine_ffi.cpp`: `defineGraph(...)` FFI, and a
  `defPorts(name)` query (port names, types, specs), which scripts lack today.
- Two front ends (decided 2026-12-21): a `G` is not an `S`, and an S graph function is not
  lowered to a graph def. An S is type-inferred while a G's types are known when it is made;
  not every S needs a G, and some G's have no S. A G carries its `Shape`, and each wrapper
  computes its output shape from its inputs' by synthc's broadcasting rule.
- `lang/modules/graphdef.x`: a builder with its own signal type (an inner node output). Operators
  map to the primitive-op nodes; numeric arguments become fixed input values; `inlet` /
  `control` / `outlet` declare the boundary; `defGraph(name, fn)` builds and registers.
- A generated wrapper module (from the same manifest) gives the ugens the names and argument
  orders of `common_ugens.x`, so a patch written for `defSynth` moves to `defGraph` mostly by
  changing imports.
- `live` module: a `p <- graphDef` path that skips compilation; control names come from
  `defPorts`.
- Built (2026-12-26): `G` has a width (a `Dim`); node outputs take theirs from the def at the
  node's sizes (linear in a symbolic size, probed at 1, 2, 3). `graphugens.x` has the operators,
  filters and delays by hand and exports `ugenlib/wrappers.x`, generated with `ugens.x` (one
  wrapper per entry, the function's name and port order, a source's shape as a width). A
  wrapper's node is made at the lcm of its arguments' widths (`ugenlib/wrap.x`). Built-in
  functions win over a wrapper for numbers (`0.5 sin` stays a Float). Mixing graphugens with
  synthdef in one script works, but a call with numbers only (`sinosc(1.0)`) is synthdef's; write
  `sinosc(g(1.0))`. Test: `run_graphugens_test.sh` (wrapper graphs null against hand graphs).

## Milestones (one PR each)

Status:

- Milestone 1 is implemented (`engine/src/tzpl_subgraph.*`, tests in
  `integration-tests/src/test_block_engine.cpp`, `testSubgraphs`).
- Milestone 2 is implemented: `defineGraphRaw` / `graphDefError` / `hasSynthDef` /
  `defPortNames` / `defPortData` in the bridge, `defInputs` / `defOutputs` in
  `bridge/modules/audio_engine.x`, the builder in `lang/modules/graphdef.x`, and
  `integration-tests/run_graphdef_test.sh`. The builder's core is `node` / `input` / `out`
  (which allows loops); `ugen(def, args)` is the one-call form. Operators on `G` and the
  ugen-named wrappers wait for the ugen library (milestone 4), since there are no
  primitive-op defs to map them to yet.
- Milestone 3 is implemented:
  - `tzpl_StaticPlugin` in `shared/tzpl_plugin_abi.h`: the one symbol a static plugin exports
    (`tzplp_<def>`), holding its entry points. synthc's static mode
    (`compileToCpp(..., staticPlugin = true)`) makes the entry points file-local and emits it.
  - Export: with `TZPL_STATIC_PLUGIN_OUT=<dir>` in the environment, `defSynth` writes
    `<dir>/<def>_static.cpp` and registers nothing, so any script that defines a library of
    defs (`examples/effect_synthdefs.x`) is the generator, unchanged.
  - Build: `-DTZPL_STATIC_PLUGINS_DIR=<dir>` compiles those sources into the apps and generates
    the table (`app/CMakeLists.txt`); `setStaticPlugins` / `registerStaticPlugins` register it
    on every engine. This is a second configure, since the export needs a host `tzpl_app`.
  - `-DTZPL_NO_COMPILER=ON` (or `TZPL_NO_COMPILER=1` in the environment, to try it on a
    desktop build): `defSynth` resolves a def that is already registered, by name only, and
    otherwise fails with an error that points at `defGraph`.
  - `integration-tests/static_plugins_e2e.sh` runs all of it and requires a render on the
    static build to be sample-identical to the dylib build.
  - Not done: compiling the `dlopen` calls out of the engine and bridge (needed for wasm, not
    for iOS), and a hash check that the script's graph matches the shipped def.
- Milestone 4 and milestone 5 are implemented (see their entries below).

0. `devplans/SUBGRAPH_PLAN.md`: this design, checked in.
1. **Engine subgraph nodes.** `tzpl_subgraph.*`, `defineGraph`, `runList` refactor, `borrowed_`
   outputs, `Node` ctor branch. Tests in `integration-tests/src/test_block_engine.cpp` with the
   existing test plugins. Docs: `engine/Architecture.md`, `engine/CLAUDE.md`.
   Branch after PR #23 merges (it touches `tzpl_silo.cpp` / `tzpl_node.hpp`).
2. **Language `defineGraph` + `graphdef.x`** over the defs that exist today (test plugins and any
   `defSynth` def), with `defPorts`. NRT integration test.
3. **Static registry.** synthc static mode, batch generator, `registerStaticPlugins`, CMake
   options. Test: a build with `TZPL_NO_COMPILER` plays `fxReverb` from the static table.
4. **Ugen library.** Manifest and generator (first slice built 2026-12-21: ops and filters;
   the rest 2026-12-26), wrapper module (graphugens, built 2026-12-26); inner buffers / banks
   exposed on graph defs, for `osc` and the sample players (built 2026-12-26: see Buffers and
   banks above); voiced graph defs (the engine had them; a whole sample player played as one,
   through its bank, is in `run_graphdef_buffers_test.sh`). Also, so that the library is
   always there:
   - **Linked in by default** (built 2026-12-26). `TZPL_BUILD_UGENLIB` (on) compiles
     `app/ugenlib/*_static.cpp` into `tzpl_static_plugins` with whatever
     `TZPL_STATIC_PLUGINS_DIR` holds, so every build, with a compiler or without, registers
     the 481 defs at startup. Cost: 9.9 MB of C++, a 72 MB archive, about 45 s of a clean
     `-j` build on an M-series machine (7.6 CPU minutes); `tzpl_app` is 10.9 MB.
   - **Bootstrap** (built 2026-12-26). One configure builds everything: the generated C++ is
     checked in (`app/ugenlib`), written by `tools/ugenlib/gen_cpp.sh` (which runs
     `tools/ugenlib/export.x` with `TZPL_STATIC_PLUGIN_OUT`; the language's random generator
     is seeded, since the granulators bake in values drawn when their graph is built).
     `run_ugenlib_cpp_test.sh` regenerates it and fails on any difference. iOS and web builds
     use the same sources.
   - **Library names are protected** (decided and built 2026-12-21). Defs are matched by name
     only. With a compiler, `defSynth(fn, "lpf")` would replace a registered `lpf`: existing
     graph defs keep the old one, new ones get the replacement. Without a compiler the same line
     would resolve to the library's `lpf` and ignore the graph given. So library defs are named
     `u_<name>`, and `defSynth` and `defGraph` refuse a `u_` name unless
     `TZPL_UGENLIB_GEN=1` is set, which only the library generator does
     (`audio_engine.x`, `reservedDefNameError`). The wrapper module hides the prefix.
   - **Constant outputs** (done 2026-12-21). Generated plugins set `isConst` / `version` on
     their outputs, so a ugen fed by another ugen that does not move skips its per-sample
     parameter work (`DYNAMIC_OPEN_ITEMS.md`, item 7).
5. **Live module** `<-` for graph defs; cookbook chapter. Built 2026-12-26:
   `live/proxy.x` defines a proxy from a `PxSource`: `fn() S` (compiled, as
   before), `fn() G` (registered with `defGraph` as `_pxg<silo>_<serial>`,
   a different name from the synth source's `_px...`, so a graph def never
   replaces a plugin def), or a registered def's name. Each gives a
   `PxBuilt` (def, controls, note params, references) and one swap path
   brings it up. Controls of a graph or named source are its inputs with a
   spec that are not init-only (`defInputs`); a reference from a G graph is
   `p g`, an inlet as wide as the proxy, its port found by name. Patterns
   into a graph or named source came with the init-only follow-ups below
   (a voiced def describes its note parameters). Found on the way: an inlet took its shape from the
   first input it fed, so a control feeding a 2-wide and then a 1-wide node
   was refused; it now takes the narrowest (the one the rest broadcast
   from). Tests: `run_live_test.sh` stages live.graph (`live_graph_check.x`)
   and an NRT null of one session with S sources against G sources
   (`live_graph_nrt.x`, 2.9e-6). Cookbook chapter 13.

Init-only follow-ups (built 2026-12-27), the three left open when
`initControl` went in:

- OSC `/engine/newNode` and NATS `engine.newNode` take instantiation arguments (integers
  after the node ID) and initial values (a name, then its numbers), as `newNode(def, id,
  args, values)` does. Tests: local-dispatch cases in `test_osc` / `test_nats`.
- The live module gives a proxy's stored values for init-only inputs to `newNode` at every
  swap; a `set` or map `<-` that changes one while the source plays makes the source anew
  (`PxSource.again`: the last `PxBuilt`, no rebuild) with a crossfade. Tests:
  `live_init_check.x`, and `live_init_nrt.x` (the level heard before and after).
- Per voice: synthdef's `initNoteParam` is a note parameter at reset rate, read in
  `resetVoice` and latched for the note with what is computed from it. A voiced plugin
  describes its note parameters through the optional symbol `loadNoteParamDefs` (and the
  static plugin entry of that name): name, columns, spec, init-only. The engine keeps them
  (`NodeDefInfo::noteParams`, passed on by a voiced graph def), reports them
  (`DefDesc::noteParams`, the bridge's `defNoteParams`), and refuses a `noteSetParams` that
  changes an init-only one (`tzpl_errInitOnlyInput`; `rtNoteSetParams` too). The live module
  reads them for graph and named sources, so patterns play into those. Tests:
  `testInitNoteParams` in `test_block_engine`, `init_note_param_check.x` in
  `run_init_only_test.sh`, and the named-def cases in `live_pattern_check.x`.

Platform ports (iOS audio backend, AudioWorklet backend with one silo and no blocking, wasm
SIMD / denormal branches, the VM's tail-call requirement) are separate work that milestone 3
unblocks; they are not in this plan.

## Verification

- `./build.sh`, then `./build/integration-tests/test_block_engine`. New cases:
  - a chain `counter -> * -> +` as a subgraph gives the same samples as the same three nodes
    patched flat, including with a mid-block connect and a mid-block start and free;
  - pointer checks for the no-copy claim: the inner input's `chanPtrs_[c]` equals the outer
    source's `bufs_[c]`, and an outer destination's `chanPtrs_[c]` equals the inner output's
    buffer;
  - an inner feedback loop matches the flat graph in both feedback modes; an outer cycle
    through a subgraph matches too;
  - fan-in and a crossfade onto a subgraph inlet; `replaceNode` between two subgraphs;
    `setInput` by name on an exposed inlet; an unconnected inlet holds its spec's init value;
  - definition errors: unknown def, type mismatch, double source, nested graph def;
  - create and free 1000 instances with no leak (`DEBUG_NODES` counters).
- `./build/integration-tests/test_graph_shadow`: a subgraph appears as one node.
- `cd lang/tests && bash run_tests.sh` and the integration sweep stay green.
- Milestone 2 on: an NRT render of a `defGraph` patch compared sample-for-sample with the
  equivalent flat patch (`safetyLimiter(false)`), driven by a new
  `integration-tests/run_subgraph_test.sh`.
- Benchmark in `benchmarks/block_engine/`: N-ugen subgraph vs the same N nodes flat (expect
  equal or better, since the subgraph skips the sort and per-node table lookups) and vs the
  fused `defSynth` of the same graph (the cost of not fusing, for the docs).
