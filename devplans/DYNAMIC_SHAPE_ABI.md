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

**Step 3 is done:** a run-time voice count (Tier 1), the first general body.

- `defSynthVoices(fn, name)` builds a voiced def whose voice count is given per node:
  `newNode(def, id, [voices])`. The count in the graph is the default. The plugin holds two
  bodies: the def exactly as `defSynth` compiles it, used at the default count, and a general
  body used at every other count. A static plugin export does this for every voiced def that
  allows it, `defSynth` included; otherwise `defSynth` is unchanged.
- The general body (`genCpp(..., dynVoices)` in `codegen.x`, "Run-time voice count"):
  - The instance holds `nv`, the host's voices, and `nvp`, `nv` rounded up to 4. All per-voice
    storage has `nvp` voices and a flat layout's loops run over all of them, so the
    four-voices-at-a-time code has no tail. The padding voices never get a note.
  - Per-voice state is allocated in `<name>_allocArgs`; arrays that were locals of `process`
    are scratch members of the instance.
  - The sum over voices folds `nv` rows (`reduce_rows_n`).
- **How a missed literal is caught.** `compile.x` imports and generates the def at two stand-in
  voice counts (20 and 28) and requires the same text. A graph that needs the number (it
  reshapes or indexes the voicer's output) fails that check and is refused with a message;
  so would a place in the code generator that still wrote the count as a number. In the dump
  corpus 29 of the 38 voiced graphs pass; the other 9 all `reshape([-1, 2])` the voices.
- `genVariantPlugin` takes an optional general body: tuples in the variant list get their
  specialised body, everything else goes to the general body's own `shapes` and `alloc`.
  Tiers 2 and 3 plug in the same way.
- Tests: `integration-tests/run_dyn_voices_test.sh`. It renders nodes of 4, 16, 3, 5 and 6
  voices from defs that declare 4, and it builds every corpus synth that has a general body
  both ways (general body alone, and the same count compiled in) and requires the same
  samples from `forms_equiv`, at the declared count and at 3.
- Cost, measured with `forms_equiv --timeall` (every voice playing, the count the graph
  declares): the general body takes 1.04 to 1.36 times as long as the fixed body on the
  library instruments, and 1 to 2 ns a sample more on trivial synths (up to 2.6 times a
  very small number). Passing the per-voice pointers to `process` as parameters, with or
  without `__restrict`, did not change that, so it is not aliasing. What is left is the
  loop forms: with the count unknown the voice loops are not unrolled or fused with the sum
  over voices, and the voicer's output goes through memory. Not yet attempted: folding the
  sum into the voice loop.

**Step 4 was tried and set aside:** `replicate(n, fn)` (Tier 2), built on the voicer form.
It worked and passed its tests, but it is the wrong base, so it is not in the tree. The next
step is Tier 3 itself, with its own design document first.

- What was built: `replicate(n, fn)` as a voicer with no notes. The per-copy inputs were the
  columns of the voicer's parameter matrix and separate ports outside; `defSynth` built the
  fixed body at the default n and the general body elsewhere.
- **Cost.** ns a sample, best of 3, `forms_equiv --time`, audio inputs moving and controls
  held. "Ordinary" is the same def written at a fixed width (`control(name, spec, n)`).

  | | ordinary | replicate, fixed | replicate, general |
  |---|---|---|---|
  | lpf x1 | 0.44 | 4.9 | 3.5 |
  | lpf x2 | 0.79 | 6.4 | 4.4 |
  | lpf x4 | 2.7 | 6.8 | 6.2 |
  | lpf x8 | 2.9 | 9.0 | 11.2 |
  | lpf x16 | 3.4 | 14.4 | 21.0 |
  | sinosc x1 | 1.2 | 3.0 | 4.8 |
  | sinosc x4 | 3.6 | 2.4 | 5.0 |
  | sinosc x8 | 4.5 | 5.4 | 5.9 |
  | sinosc x16 | 8.6 | 8.8 | 10.2 |
  | tanh shaper x1 | 0.72 | 2.3 | 4.4 |
  | tanh shaper x4 | 3.5 | 5.6 | 6.8 |
  | tanh shaper x16 | 13.7 | 22.7 | 22.9 |

  A generator (no audio input) was within 1.0 to 1.4 times of the ordinary def from 2 copies
  up. A def with an audio input was 1.2 to 8 times slower, the filter worst. The ordinary def
  runs each channel along the block (four samples a vector, or a block form of the
  recurrence, state in registers); the voicer form runs every copy at each sample, with its
  inputs transposed into rows first, state in memory, and outputs scattered a sample at a
  time. Running four copies at a time over the whole block (the voice-group form) did not
  help (lpf 10% better, sinosc up to 2 times worse). Not profiled.
- **Why set aside.** The study says replicate should be Tier 3 restricted to one outermost
  dimension, so that Tier 3 widens it. The voicer form is not that: Tier 3 would replace it.
  The cost above comes from the voicer form, and the "ordinary" column is the loop Tier 3
  generalises. The construct also needs a rule Tier 3 does not (an input is per copy if it
  is declared in the body).
- **Kept from it:**
  - An outlet fed by the voicer itself takes the run-time voice count (`_isDynOut` in
    `codegen.x`): a channel a voice, `shapes` setting the output's leading dimension. So a
    voiced def can put its voices out separately under `defSynthVoices`. Corpus graphs
    `voice_out` and `voice_out2`; a render check in `run_dyn_voices_test.sh`.
  - `shapes` addresses a port by its serial (the index into `ins`), not its position in the
    inlet list, and sets output dims.
  - `forms_equiv` gives each channel of a multichannel control its own value (not in
    `--zero`), so per-channel parameters are told apart.

**Not done:**

- A run-time channel count or other dimensions (Tier 3 of the study).
- The general body's cost, above.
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

A def is specialised for the argument tuples its author lists (`defSynthArgs`), or for the
all-default arguments alone (`defSynthVoices`). `alloc` picks:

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

## What synthc emits (Tier 1)

For `voicer(8, ...)` compiled with a run-time voice count:

```c
typedef struct ksPluck {
    ...
    i32 nv, nvp;            // voices: the host's, and rounded up to 4
    f32 (*voice_v5);        // was f32 voice_v5[8]
    ...
    f32* s_v67;             // scratch: was a local array of process
} ksPluck;

ksPluck* ksPluck_allocArgs(int32_t maxBlock, const int64_t* a) {
    ksPluck* p = (ksPluck*)calloc(1, sizeof(ksPluck));
    p->funs = ksPluck_funs;
    p->nv = (i32)a[0];
    p->nvp = (p->nv + 3) & ~3;
    ok &= (p->voice_v5 = (decltype(p->voice_v5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v5))) != nullptr;
    ...
    if (!ok) { ksPluck_release(p); return nullptr; }
    for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;   // the padding voices
    return p;
}

ksPluck* ksPluck_alloc(int32_t maxBlock) { const int64_t a[1] = {8}; return ksPluck_allocArgs(maxBlock, a); }

static tzpl_SErr ksPluck_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
    if (a[0] * 3 > 65536) return tzpl_errResourceLimit;
    ins[3].dims[2] = (uint32_t)a[0];        /* notes: {voices, 3} */
    return tzpl_errNone;
}
```

Loops over voice state run to `nvp`; anything that faces the host (the channels of `notes`,
`resetVoice`'s bound, the idle bookkeeping, the sum over voices) runs to `nv`.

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
