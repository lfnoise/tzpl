
# Audio Engine

A real-time audio engine that loads native synth plugins and supports dynamic patching
with multi-channel connections, cross-fading, polyphonic voice management, and
sample-accurate command scheduling.

## Project Layout

All source files live in `src/` with the `tzpl_` prefix.
The shared plugin ABI header lives in `../shared/tzpl_plugin_abi.h`.

| File(s) | Role |
|---------|------|
| `tzpl_client_interface.hpp/cpp` | Public API: engine lifecycle, command bundling, plugin loading |
| `tzpl_audio_backend.hpp` | AudioBackend interface (device open/start/stop/streamTime) + `processAudioBlock()` |
| `tzpl_audio_backend_rtaudio.hpp/cpp` | Default RtAudio backend (CoreAudio/ALSA), separate-input-device staging, macOS sample-rate listener |
| `tzpl_engine.hpp/cpp` | Engine struct, safety limiter, built-in node defs, NRT/dead-node threads |
| `tzpl_silo.hpp/cpp` | Parallel processing unit: node tables, topological sort, audio processing, command dispatch |
| `tzpl_node.hpp/cpp` | Node, InPort (value stages), OutPort, NodeDef — the graph data model |
| `tzpl_command.hpp`, `tzpl_command_subclasses.hpp` | Command base class, beat-sorted queue, all concrete command types |
| `tzpl_xfader.hpp/cpp` | Crossfader node: block form, fractional start, nesting, retire after the block |
| `tzpl_subgraph.hpp/cpp` | Graph defs (`defineGraph`): a predefined graph of nodes, sorted at definition, run as one subgraph node |
| `tzpl_fade_curves.hpp` | The 7 fade curves and the fade position function (faders and ramps) |
| `tzpl_note_voicer.hpp` | Engine-side voice allocation for voiced synths |
| `tzpl_atomic_fifo.hpp` | Lock-free SPSC FIFO for RT-safe inter-thread communication |
| `tzpl_sexpr.hpp/cpp` | S-expression parser for text-based commands |
| `tzpl_common.hpp` | Type aliases (`f32`, `i64`, SIMD types) |
| `tzpl_hash.hpp` | 64-bit hash function for node/def lookup |
| `tzpl_random.hpp` | xoroshiro128++ PRNG, SIMD-templated |
| `tzpl_complex.hpp` | Complex number utilities |
| `tzpl_plugin_interface.hpp` | Legacy/reference plugin helpers (mostly commented out) |
| `tzpl_test_plugins.hpp/cpp` | Hand-written v3 test plugins (sinosc, +, *, voicer, pass, counter, vtest, rec) |
| `main.cpp` | Old manual test driver |
| `RtAudio.h/cpp` | Third-party cross-platform audio I/O (CoreAudio on macOS) |

## Building

- Currently uses Xcode. A CMakeLists.txt also exists.
- Requires C++23 or later.
- macOS (CoreAudio) or Linux (ALSA/JACK/Pulse). SIMD via `<simd/simd.h>` on macOS, Clang `ext_vector_type` + Sleef elsewhere (`shared/tzpl_simd.hpp`).
- Links CoreAudio and CoreFoundation frameworks.

## C++ Coding Style

- East const: `Record const&` not `const Record&`.
- Prefer `std::print` over iostream.
- Prefer `std::format` over string concatenation with `+`.
- Everything is in the `engine` namespace (except the C ABI header).

## Key Architectural Concepts

- **Silos**: Independent parallel processing units, each with its own node graph, worker thread, and command queue. Silo 0 runs on the audio callback thread; silos 1..N-1 run on dedicated worker threads. Outputs are summed via binary-tree reduction.
- **Two-stage commands**: Stage 1 (`doRT`) runs on the RT thread; stage 2 (`doNRT`) runs on a background thread for cleanup/deallocation. Commands are bundled atomically via `begin()`/`go(silo)`/`sched(silo, ...)` -- the target silo is chosen at submit, where the whole bundle is validated and materialized; an invalid bundle is discarded in its entirety (atomic abort).
- **Lock-free FIFOs**: All RT <-> NRT communication uses `AtomicFifo` (SPSC). No locks or allocations on the audio thread.
- **Zero-copy connections**: Connecting an InPort to an OutPort points each inlet channel at the outlet channel it broadcasts from. No data copying during audio processing.
- **Hidden helper nodes** (`nodeID == -1`, invisible to the topology shadow): crossfaders for smooth transitions, mixers for fan-in (chained when a mixer fills up, so fan-in is unbounded), and fold adapters when an outlet's shape is larger than its inlet's in some dimension (broadcasting needs no node). Rule for anything that re-routes a source: **connect the new link before breaking the old one** -- adapters retire themselves the moment they have no destination, and mixers and crossfaders the moment their output feeds nothing (`Silo::unlink` is the one place links break; fades on a fan-in inlet take the mixer over, and it retires when the fade ends).
- **Block processing** (ABI v3): nodes process up to `blockSize` samples per call (`process(off, n)`). Every port channel is its own buffer; connections remap channel pointers (broadcasting is free; folding uses a hidden node). Unconnected inputs hold per-channel value stages (step, ramp, impulse) rendered at their sample. Commands and silo tasks run in time order; node start/free/resetVoice split the node's block, and a graph edit mid-block first runs the nodes up to it (`Silo::runToEdit`), so each part of the block runs under its own graph. A connection may close a cycle: the silo runs the cycle's nodes a sample at a time with the closing connection a sample late (`feedbackMode` sample, the default), or a block at a time with it a block late (`block`). See `devplans/BLOCK_ENGINE_PLAN.md`.
- **Subgraph nodes**: `defineGraph` registers a graph of nodes (by def name) as a def; `newNode` then instantiates the whole graph as one node. Inner nodes are hidden, fixed, and sorted at definition time, never on the audio thread. No sample copy at either edge: an inner input fed by an inlet copies the inlet's channel pointers when it renders (`InPort::outerIn_`), and an outlet's port arrays are the inner output's (`OutPort::borrowed_`). One level of nesting. A graph def's own buffers and banks are bound to inner ones (`GraphDefDesc::buffers` / `banks`); a swap on the subgraph node goes into each bound inner store.
- **Instantiation arguments**: `newNode(def, id, args)` sizes a node by integers (voices, channels). The plugin's optional `loadArgDefs` symbol gives `shapes(args)` (also the validator) and `alloc(maxBlock, args)`; `resolveNodeShape` runs them NRT and the node's ports are built from the result. A def's own port table is its default-argument shape; read a node's shapes from its ports, never from its def.
- **Crossfaders**: Temporary nodes spliced into the signal graph for smooth transitions. They self-remove when the fade completes.
- **Topological sort**: Depth-first from the output node, generation-stamped (never walks the old list). Re-sorted only when connections change.

## Plugin ABI

Plugins are `.dylib` files exporting a `load` function. The stable C ABI is defined in
`../shared/tzpl_plugin_abi.h`. Plugins extend `tzpl_SynthData` with custom fields and
provide a `tzpl_SynthFuns` function table (alloc(maxBlock), free, init, process(off, n), resetVoice, swapBuffer). Voiced synths have a `notes` input tensor driven by the engine's voicer.

## Thread Safety Rules

- Never allocate or free memory on the RT thread.
- Use `AtomicFifo` for all cross-thread data passing.
- NRT operations are protected by `nrt_lock_` mutex.
- Dead nodes are pushed to a FIFO and deleted by a background thread.
- Worker threads run at SCHED_RR priority 63.
