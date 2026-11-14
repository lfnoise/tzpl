# Design: plugin ABI additions for instantiation arguments

For Tiers 1 to 3 of `DYNAMIC_SHAPE_STUDY.md`: a def whose port shapes and state are sized by
integers given when a node is created.

## Status

**Step 1 is done:** the ABI symbol, the engine side, and variants-only plugins from synthc.

- ABI: `tzpl_ArgDef`, `tzpl_ArgDefList`, `loadArgDefs`, the `tzpl_StaticPlugin` entry.
- Engine: `resolveNodeShape`, per-node shapes in `Node::setupSynth`, the plugin's `alloc`,
  `Node::args_`, `DefDesc::args`, `getDefDesc(e, name, args, out)`, arguments in the topology
  shadow. Test plugins `passN` and `vtestN`; `testNodeArgs` in `test_block_engine`.
- synthc: `defSynthArgs(fn(a [Int]) S {...}, name, [("chans", 2)], [[1], [2], [4]])` compiles
  one variant per tuple into one plugin (`genVariantPlugin` in `codegen.x`), as a dylib or a
  static plugin. Variants must agree in everything but port shapes.
- Language: `defArgs(def)`, `defInputs(def, args)`, `defOutputs(def, args)`, and `newNode` with
  arguments by name (`["voices": 4]`).
- Tests: `integration-tests/run_node_args_test.sh`; `static_plugins_e2e.sh` covers a variants
  def linked statically.

**Step 2 is done:** the surface around step 1.

- Graph defs: `GraphDefDesc::args` (the graph def's own arguments) and `nodeArgs` (an inner
  node's, each a constant or one of the graph def's). `graphShapes` works out the inner and
  outer shapes for given arguments; `resolveNodeShape` calls it for a graph def, and
  `buildSubgraph` sizes the inner nodes. In `graphdef.x`: `arg(name, init)`, `dim(n)`,
  `nodeN`, `ugenN`, `ugenOutsN`.
- App: the graph view shows a sized node with its own port shapes and its arguments in the
  title (`gainN(4)`); the control builder and `ui.control` use the node's shapes
  (`getNodeDefDesc`).
- `play(def, [4])` and `play(def, ["chans": 4])`.

**Not done:**

- The general body (a def sized at run time for arguments outside its variant list): Tiers 1
  to 3 of the study.
- Default variants. The author lists every tuple; nothing adds 1 and 2 automatically.
- The live module. A proxy compiles its own def from a graph function at the width `ndef`
  was given, so it has nothing to pass arguments to until proxies can play a named def
  (milestone 5 of `SUBGRAPH_PLAN.md`).
- A fixed-size voiced def's `voices` limit does not reach through a graph def (the voicer is
  the outer node's); `defineGraph` refuses it. A voiced def that sizes itself works.

## Goals and constraints

- One mechanism for all three tiers: a voice count (Tier 1), a replication width (Tier 2),
  several dimensions (Tier 3).
- **No ABI version bump.** The header's rule is that `tzpl_SynthDef` and `tzpl_SynthFuns` must
  not grow (they are returned and embedded by value); additions are optional exported symbols,
  as `loadBufferDefs` is. Plugins built before this keep loading unchanged.
- A new plugin on an old engine still works, at its default arguments.
- Everything argument-dependent is resolved off the audio thread, when the node is built.
- Only port **shapes** vary. The number of ports, their names, element types, specs and the
  note-parameter columns are fixed per def.

## What a plugin adds

One optional symbol, `loadArgDefs`, returning the def's arguments and two functions:

```c
/* One instantiation argument: a dimension (a positive integer), `init` when
 * not given. There is no range here: what is acceptable is whatever `shapes`
 * accepts. */
typedef struct tzpl_ArgDef {
    const char* name;      /* "voices", "chans", ... (for introspection and errors) */
    int64_t init;
} tzpl_ArgDef;

typedef struct tzpl_ArgDefList {
    int num_args;
    const tzpl_ArgDef* args;

    /* The port shapes of an instance made with `args` (always num_args of them,
     * already defaulted by the host, each >= 1). `ins` and `outs` arrive holding
     * the def's static shapes, one per port in port order; overwrite the ones
     * that depend on the arguments. This is also the validator: return an error
     * for arguments the def does not accept (an upper limit, a power of two, a
     * relation between two arguments, a value no body was compiled for).
     * Pure: no allocation, callable repeatedly. */
    tzpl_SErr (*shapes)(const int64_t* args, tzpl_Shape* ins, tzpl_Shape* outs);

    /* Make an instance for `args`, in place of tzpl_SynthFuns.alloc. The plugin
     * sets the instance's `funs` itself, so it may choose among compiled bodies
     * (see "Specialised bodies"). NULL on failure. */
    struct tzpl_SynthData* (*alloc)(int32_t maxBlock, const int64_t* args);
} tzpl_ArgDefList;

/* Optional plugin symbol "loadArgDefs". Absent: the def takes no arguments. */
typedef tzpl_ArgDefList (*tzpl_LoadArgDefsFun)(void);
```

`tzpl_StaticPlugin` gains a `loadArgDefs` entry. That struct can change freely: a static plugin
is always compiled together with its host.

The rest of the plugin is as today, and describes the def **at its default arguments**:

- `load()` returns the static port table with the default shapes, and `maxVoices` for them.
- `funs.alloc(maxBlock)` makes a default instance.

That is what an older engine sees. A newer engine treats a `newNode` with no arguments as one
with every argument at its `init`, and goes through `shapes` and the new `alloc` like any other.

## What the engine does at `newNode(def, id, args)`

All in `applyNewNode` and `Node`'s constructor, on the NRT side, under `nrt_lock_`:

1. **Resolve the arguments.** Missing trailing ones take `init`. More than `num_args`, or one
   below 1: the bundle fails (`errNotImplemented`, `errResourceLimit`, as Tier 0).
2. **Ask for the shapes.** Copy the def's port types, call `shapes(args, ins, outs)`, and check
   the result exactly as a loaded def's ports are checked (`validSynthDefArrays`: valid rank and
   dims, at most 65536 channels). An error from `shapes`, or a failed check, fails the bundle.
   This is the only validation of the argument values: the engine knows no ranges.
3. **Build the ports** from those shapes. Today `Node::setupSynth` reads them from the def; it
   would take the resolved array. This is the only place the engine reads shapes from a def.
   After it, `connect`, broadcasting, the sort, `replaceNode` and the voicer all read the
   node's own ports, as now.
4. **Allocate** with `alloc(maxBlock, args)`, then take the node's function table from the
   instance (`node->funs = synth->funs`) where today it writes the def's table into the
   instance.
5. **Voices.** The voice allocator is sized from the rows of the node's `notes` port, which is
   what the constructor already does. `def.maxVoices` stays the default-argument value.

The node records its arguments, so they can be read back.

## Tier 0 stays, under the same call

A voiced def **without** `loadArgDefs` keeps the Tier 0 behaviour: the engine treats it as
having one argument, `voices`, with `init = maxVoices`, refuses a value above `maxVoices`
itself (the plugin has no `shapes` to ask), and applies it by limiting the allocator. So `newNode("ksPluck", id, [4])` means the same thing whether the plugin
was compiled for a fixed maximum (Tier 0) or sizes its voices (Tier 1), and introspection
reports the argument either way.

## Specialised bodies

A specialised body is the def **compiled as usual with the dimensions substituted**. synthc
runs the whole pipeline on it with every dimension a literal, exactly as for a def written with
those numbers, so it gets every optimisation it gets today. Nothing new is needed in the
compiler to make one.

By default a def is specialised for each argument at 1 and 2, and for the all-default
arguments; the def's author can list other argument tuples. `alloc` picks:

```c
tzpl_SynthData* lpf_alloc(int32_t maxBlock, const int64_t* args) {
    switch (args[0]) {
        case 1:  return lpf_s1_alloc(maxBlock);     /* compiled with chans = 1 */
        case 2:  return lpf_s2_alloc(maxBlock);     /* compiled with chans = 2 */
        case 8:  return lpf_s8_alloc(maxBlock);     /* the default */
        default: return lpf_n_alloc(maxBlock, args[0]);   /* the general body */
    }
}
```

Each body has its own state struct, `process`, `init`, `reset` and `resetVoice`. Nothing outside
the plugin sees the difference; all bodies present the port shapes `shapes()` reports.

**A def may have specialised bodies only.** Then `shapes` refuses every other argument tuple.
That needs no symbolic dimensions in synthc at all: it is today's compiler run several times
into one plugin. So the ABI, the engine side and a finite set of variants per def can ship
before any of the general-body work of Tiers 1 to 3, and already answer the parameterised defs
question for a library that ships without a compiler (`lpf` at 1, 2, 4 and 8 channels as one
def, not four names). The general body is added later behind the same `alloc`, with no change
visible outside the plugin.

## Introspection

- `DefDesc` gains the argument list. Its ports remain the default-argument ports.
- `getDefDesc(e, name, args, out)`: the ports for given arguments, by calling `shapes`. It is
  stateless, so the graph view, the node-control builder and `defInputs` / `defOutputs` can ask
  for any instance's ports from its def name and arguments.
- The topology shadow's "add node" record carries the arguments, so the graph view can do that.
- Language: `defArgs(name)` alongside `defInputs` / `defOutputs`; `defInputs(name, args)`.
- Language: arguments by name as well as by position, `newNode("ksPluck", id, ["voices": 4])`.
  The names are resolved to positions with `defArgs` before the call; the engine and FFI take
  positions only.

## Graph defs

- An inner node may be given arguments. Each is a constant or a reference to one of the graph
  def's own arguments, which makes the graph def itself parameterised.
- The run order is still worked out at definition: arguments change shapes, not topology.
- Every link is checked at the default arguments when the graph is defined, so a definition
  error shows up there. For a node made with other arguments the links are checked again
  once the inner shapes are known, and a shape that no longer broadcasts fails the bundle
  (`errChanMismatch`).
- A graph def has no plugin functions behind its arguments: `NodeDefInfo::argDefs` carries
  the names and defaults only, and the engine asks `graphShapes`.

## Compatibility

| Plugin | Engine | Result |
|---|---|---|
| Old (no `loadArgDefs`) | New | Unchanged. If voiced, takes `[voices]` as in Tier 0. |
| New | Old | Loads; every node is a default-argument instance. `newNode` with arguments is not available. |
| New | New | Arguments apply. |

No struct that crosses the boundary changes layout, so `TZPL_PLUGIN_ABI_VERSION` stays 3.

## What synthc emits (Tier 1 example)

For `voicer(8, ...)` in a def whose voice count is an argument:

```c
static const tzpl_ArgDef ksPluck_args[] = { {"voices", 8} };

static tzpl_SErr ksPluck_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
    if (a[0] > 65536) return tzpl_errResourceLimit;
    ins[3].dims[2] = (uint32_t)a[0];        /* notes: {voices, 3} */
    return tzpl_errNone;
}

tzpl_SynthData* ksPluck_allocArgs(int32_t maxBlock, const int64_t* a) {
    ksPluck* p = (ksPluck*)calloc(1, sizeof(ksPluck));
    p->nv  = (int32_t)a[0];
    p->nvp = (p->nv + 3) & ~3;              /* padded: voices run four at a time */
    p->voice_v5 = (f32*)calloc(p->nvp, sizeof(f32));
    ...
    p->funs = ksPluck_funs;
    return (tzpl_SynthData*)p;
}
```

`funs.alloc(maxBlock)` becomes `ksPluck_allocArgs(maxBlock, defaults)`.

## Decisions (settled)

1. **One symbol carrying two function pointers.** A def either has all of it or none.
2. **Positional arguments** in the engine and FFI; the language also accepts them by name.
3. **Shapes only.** The port count and element types cannot depend on the arguments. A ugen
   with N outputs is one port of N channels, not N ports.
4. **Dimensions only.** An argument is a size. Arguments that select a mode (an interpolation
   kind, say) are not part of this: they would need conditional code in the def.
5. **`voices` is always the name** of the voice-count argument, so the Tier 0 fallback and a
   Tier 1 plugin are indistinguishable to callers.
6. **No ranges in the ABI.** `shapes` validates.
7. **Specialised bodies are ordinary compiles** with the dimensions substituted.
