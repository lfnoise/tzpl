# Feasibility study: run-time counts for synthdef plugins

Question: can a compiled synthdef take integer arguments when a node is created, to size its
voices, channels or layers, instead of having every count baked in at compile time? If so, one
plugin serves a family of defs, which matters most where there is no compiler
(`SUBGRAPH_PLAN.md`).

This is a reading of the code as of 2026-11-13, not an implementation. Nothing here has been
prototyped or measured. Line numbers are approximate.

All four tiers are built (Tier 2 as a case of Tier 3). What is still open is in
`DYNAMIC_OPEN_ITEMS.md`.

## Summary

| Case | Feasible? | Work |
|---|---|---|
| Voice count up to the compiled maximum, chosen per node | Yes, nearly free | Small, engine only |
| Voice count sized at instantiation (no compiled maximum) | Yes | Medium, in synthc's voicer emitters |
| Channel count of a def that is N independent copies of the same thing | Yes, by treating channels like voices | Medium to large; new front-end construct |
| A dimension anywhere in a graph that is fixed or dynamic, as in Eigen | Yes | Large but incremental: a dimension algebra, heap storage, a general loop form |
| Counts that host code uses to build N distinct nodes (stages, taps) | Not as a dimension | Variants, or a run-time loop construct (`for_`) |

The useful unit is a **replication axis**: one outer dimension along which the whole body is
repeated, which the body's own signals never see. The voicer already is one. Generalising it
covers voices and channels with one mechanism. Replication preserves channels: N in, N out.
It never sums; a reduction is always written explicitly (the voicer's `sum` is the one
conventional case).

Replication is the first, restricted case of a dynamic dimension: outermost, and only
broadcast along. The general case, a dimension anywhere in a graph that is either fixed or
dynamic, is also feasible; the Eigen library is the existence proof (Tier 3). It costs more,
so the tiers are ordered to reach it in steps, each useful on its own.

## Why the voicer is the model

Before code generation, `maxVoices` is used as a number in three places only
(`synthc/importer.x:980-988`, mirrored in `types.x`):

- the voicer node's output shape, `prependDim(bodyShape, maxVoices)`;
- the `voicerK(mv)` payload;
- the `notes` inlet shape, `matrix(maxVoices, cols)`.

Every signal inside the voice body has its per-voice shape. `white()` in a body is a scalar.
Replication is implied by graph membership, not carried as a dimension. No analysis pass reads
`maxVoices`. The library pattern after a voicer is always `sum` or `sum(0)`, a reduction over
the voice axis.

In the generated C++ the voice count is a literal, at about 70 sites, but almost always as a
loop bound or an array size:

```
f32 voice_v5[8];                         // state: struct arrays
for (int v = 0; v < 8; ++v) { ... }       // per-voice loops
for (usize G = 0; G < 8; G += 4) { ... }  // groups of four voices
reduce_rows<8, 1>(0, v65, ...)            // the sum over voices
```

Indexing inside those loops (`i >> shift`, `i & mask`) comes from the per-voice channel count,
not from the voice count. The flat/AoS layout choice also depends only on per-voice channels.

## Tier 0: a per-node voice limit (small)

The engine's `NoteVoicer` is built per node from the `notes` port's rows, capped by
`def.maxVoices` (`engine/src/tzpl_node.cpp`, the voiced branch of `Node`'s constructor). A node
created with a smaller limit would simply never be given notes on the upper rows. The plugin
needs no change: voices that get no notes go idle after the `silence` time and are skipped four
at a time.

- What it gives: `newNode("ksPluck", id, voices = 4)` on a plugin compiled for 32.
- What it does not give: memory still scales with the compiled maximum (per-voice delay lines
  are allocated for every voice), and a voicer compiled with `silence` 0 does not skip.
- Work: an argument on `newNode`, one line in the constructor, the FFI and bundle plumbing.

This answers the parameterised-def problem for voice counts on its own, and nothing later
depends on it.

**Implemented.** `newNode(def, id, args)` in the engine (`tzpl_client_interface.hpp`), where
`args[0]` is the voice count for a voiced def; `newNode(def, id, [voices])` in
`audio_engine.x` and as a `Bundle` builder. A count outside 1 .. the def's maximum fails the
bundle with `errResourceLimit`; an argument for an unvoiced def, or a second argument, with
`errNotImplemented`. It works for voiced graph defs too. Tests: `testVoiceLimit` in
`integration-tests/src/test_block_engine.cpp`. The `args` list is the same one Tiers 1 and 2
would extend.

## Tier 1: voices sized at instantiation (medium)

What has to change in synthc's output, all in the voicer emitters:

| Today | Needed |
|---|---|
| Per-voice state as struct arrays (`voice_vX[N*C]`, delays, RNG, bank slots, `vidle`, `pg_vforce`) | Pointers, allocated in `alloc` |
| Loop bounds `N`, `N*C` as literals | A member, `p->nv` |
| Stack scratch in `process` sized by N (`vlive`, `vpeak`, `vgoff`, per-loop temps) | Scratch allocated in `alloc` |
| Voice-group copies sized by `sizeof(p->voice_X) / N` | Sized explicitly (the `sizeof` trick breaks on pointers) |
| `reduce_rows<N, C>` (template arguments) | A variant taking rows at run time |
| SIMD form chosen when `N*C % 4 == 0`; no-loop form when `N*C == 4` | Round N up to a multiple of 4 internally, padding voices permanently idle, and always emit the loop form |
| `def.maxVoices`, `notes` shape in the static port table | Per instance (see "Engine and ABI") |

`vidle` is already padded to a multiple of four for the same reason. With N padded, the
four-wide voice code is unchanged, so I would expect no measurable speed difference from the
compiled-N form; that needs checking, mainly for pointer aliasing on state that is a struct
array today.

A dynamic voicer's output could only feed a reduction over the voice axis. Any other use
(indexing a particular voice, reshaping) needs the number. Every library instrument already
fits.

**Implemented** (`defSynthVoices`; see step 3 in `DYNAMIC_SHAPE_ABI.md`). The speed
expectation above was wrong: the general body measured 1.04 to 1.36 times the fixed body on
the library instruments, and the cause is not aliasing. The default count therefore keeps
the fixed body.

## Tier 2: channels as replication (medium to large)

A channel count is harder than a voice count if it stays an ordinary dimension, because the
count picks the form of the code, not just its bounds:

| Channels | What synthc emits today |
|---|---|
| 1 | No channel loop; scalar members; block-scan and state-space forms for recurrences; four samples per vector |
| 2, 3 | A scalar `for` over channels, or four samples per vector; state-space form (C < 4) |
| 4 | No loop; one vector op per node |
| 8, 16 | `for (i += 4)` over vectors |
| 12 and other non powers of two | Scalar loop; `%` or a literal `bmap` table for broadcasts; AoS in a voice body |

On top of that the front end stores every dim as an `Int`, broadcasts by lcm, changes rank when
a count is 1 (`chansShape`), and materialises constants per channel. None of this can carry an
unknown.

The way through is not to make the dimension symbolic but to hide it, as the voicer does:

    replicate(fn)          -- body compiled once at its own fixed shape;
                           -- N copies, N chosen when the node is created

- Inside the body, signals have the per-copy shape and the compiler is unchanged.
- Ports on the replication axis: an input `{N, ...}` is read per copy (as `notes` rows are); an
  output `{N, ...}` is written per copy to the port's channels, copy k to channel k. A scalar
  input is shared by all copies.
- **Nothing is summed.** A replicated `+` given 1, 2, 4 or 8 channels gives 1, 2, 4 or 8 out.
  Summing copies is a separate, explicit reduction after the replication. `voicer` becomes
  `replicate` plus notes, voice allocation and idle skipping, conventionally followed by `sum`.
- Mixed input widths broadcast, as in `SignalExpr`: every replicated input port has width N,
  and the engine's connections broadcast a narrower source by pointer remapping. The patching
  layer creates the node at N = the broadcast of its sources' widths. The hidden fold node that
  sums a wide source into a narrow input therefore never arises for such nodes.
- Code generation reuses Tier 1: flat SoA state, four copies per vector, per-copy delays and
  RNG.

That is exactly the shape of a unit-generator plugin: an N-channel `lpf` is N independent
filters with shared or per-channel parameters.

**Tried and set aside** (see step 4 in `DYNAMIC_SHAPE_ABI.md`). `replicate(n, fn)` built on
Tier 1's code generation works, but its body is 1.2 to 8 times slower than a fixed-width def
when it has an audio input, and Tier 3 would replace it, not widen it. The order below is
therefore changed: Tier 3 comes next, starting with one dynamic dimension that is only
broadcast along, which covers this tier.

### Specialised bodies for small N

One plugin can hold more than one compiled body and choose among them when the node is
created. The function table is already per instance (`Node` copies it from the def, and the
synth carries its own), so `alloc(args)` returns an instance whose table points at the chosen
body; the engine takes the table from the instance. Each body has its own state struct.

- **N = 1** is today's ordinary def, compiled by the existing path with its sample-vector and
  block-recurrence forms. It is exact and needs nothing new.
- **N = 2** (and perhaps 3) by unrolling: build the body graph that many times in one def and
  join the outputs. Each copy is a mono graph, so each gets the mono forms, and the semantics
  are exact: independent state and independent random streams.
- **General N**: the replicated body.

Compiling the body once at width 2 through ordinary broadcasting is NOT equivalent in general:
a scalar `white()` in the body would be shared by both channels, and a bare `sum` would reduce
across the copies.

The cost is code size, about one extra body per specialised width.

What it costs:

- **Small N.** Today a mono or stereo def gets forms the replicated one does not: four samples
  per vector for feed-forward code, and block-scan or state-space forms for recurrences. A
  replicated def at N = 1 computes four lanes to use one. For recurrences (most filters and
  oscillators) that is roughly one vector op in place of one scalar op per sample, so about
  even; for feed-forward code it could be up to four times slower. The specialised bodies
  above remove this as a risk; what is left to measure is where the general form overtakes
  the unrolled ones, which sets how many widths to specialise.
- **Anything that mixes copies** (pan, cross-coupled reverbs, matrix ops, per-channel constant
  tables) is not replication and stays fixed-shape.
- **One axis per def.** There is at most one voicer per def today; a voiced def with a dynamic
  channel count as well would need two nested axes, which I would leave out.
- **Power-of-two per-copy channels** for the flat layout, as now.

## Tier 3: fixed-or-dynamic dimensions, as in Eigen (large, incremental)

Eigen gives every dimension one of two kinds, fixed or `Dynamic`, and compiles the same
expression code for both: fixed sizes get specialised code (unrolled, no loop, stack storage);
dynamic sizes get heap storage and loops with run-time bounds, vectorised with a scalar tail.
Shapes of derived expressions are computed, and their compatibility checked, at run time.
That maps onto synthc directly:

| Eigen | synthc |
|---|---|
| A dimension is fixed or `Dynamic` | A dim is a constant, an instantiation parameter, or a simple expression of them |
| Result sizes computed at run time; mismatches assert | The shape rules run again in `alloc`, on the actual arguments; a mismatch fails `newNode` |
| Fixed-size specialisations | Today's forms, kept for fixed dims; plus the specialised bodies for small N |
| Dynamic: heap storage, packet loop plus scalar tail | State allocated in `alloc`; a general loop form |

An earlier version of this study called the general case unrealistic, because the count picks
the form of the code in so many places. That mistook choices for blockers. Under this model a
dynamic dim simply takes a default at each of them:

| Where the count decides something today | Dynamic default |
|---|---|
| Loop form (none at C = 1 or 4, vector loop at 8, scalar at 3 or 12) | The general loop. It already exists: it is what synthc emits for 3 or 12 channels, a scalar `for` with `%` broadcasting, with a literal bound. Vectorise it with a tail. |
| Rank: a count of 1 gives a scalar, not a row (`chansShape`) | A dynamic dim never collapses, whatever its value |
| Broadcast index: literal mask, `%`, or a `bmap` table | Run-time `%`, or a table filled in `alloc` |
| Broadcast rule: lcm of the two sizes | Equal, or one of them 1, checked at instantiation; or keep lcm with a run-time modulo |
| Block recurrence forms (C == 1, C < 4) | The per-channel serial or vector form; block forms stay for fixed dims |
| Flat or AoS voice layout (power-of-two channels) | Decided from the fixed dims; a dynamic inner dim takes the general layout |
| Loop merging and cuts compare channel counts | Compare dims symbolically: same parameter, or a constant |
| Constants materialised per channel | A fill in `init` for a uniform value; a per-channel list fixes that dim's size |
| `reduce_rows<R, C>`, `scan_at<S>` (template arguments) | Run-time variants |
| Static port table in `load()` | Port shapes from a function of the arguments |

What it adds over replication:

- Mixing across a dynamic axis: an N by N feedback matrix, a cross-coupled reverb, `pan` to N
  outputs.
- Reductions, scans and indexing along a dynamic axis.
- More than one dynamic dimension, such as voices by channels.

The work, in the order I would take it:

1. **Dimension algebra** in `Shape` and the shape pass: constant, parameter, product (for
   `reshape`), sum (for `join`), with equality decided symbolically. Start with the operations
   that are closed under it (elementwise, reduce along an axis, `at` / `put`, `take` / `drop`
   by constants) and reject the rest on a dynamic dim until needed.
2. **Storage**: anything sized by a dynamic dim moves from the struct to `alloc`. Tier 1 does
   this for voice state, so the mechanism exists by then.
3. **The general loop form** with run-time bounds, first scalar (today's non-power-of-two
   path), then vectorised with a tail.
4. **Run-time shape check** in `alloc`, and port shapes as a function of the arguments.
5. **The passes that decide from counts** (loop merging, cuts, recurrence forms, parameter
   groups' note columns), one at a time, each with the default above.

Tier 2's `replicate` should be specified as this scheme restricted to one outermost dynamic
dim that is only broadcast along, so that Tier 3 widens it instead of replacing it.

## What stays structural

A count that Tzopilotl code uses while building the graph makes N distinct nodes, not one node
with a dimension of N: `chain(x, n, f)`, `apverb`'s stages (each with its own build-time random
delay), `phaser`'s stages, `pink(chans)`, hand-unrolled grain streams, lists passed to `join`
/ `stack` / `select`, FFT sizes. Eigen has the same limit: the number of nodes in an expression
cannot depend on a run-time value. These stay variants, unless they are rewritten with a
run-time loop construct.

`for_` is that construct: its count is already a run-time signal and its shape does not depend
on the count. No library uses it yet. Stages that are identical (a phaser's all-pass sections)
could become a `for_`, or a dynamic dimension with a scan along it; stages that differ per
index need a table sized by the dynamic dim.

## Engine and ABI

The engine is already per-instance where it matters. Port shapes are read from the def once,
in `Node::setupSynth`; `connect`, broadcasting, the sort and the voicer all read them from the
node afterwards. Needed:

- `newNode(def, id, args)` with a few integers, through the command, the FFI and `Bundle`.
- Plugin side, as optional additions in the style of `loadBufferDefs`: the arguments a def
  takes (name, range, default), a function giving its port shapes for given arguments, and an
  `alloc` that receives them. `tzpl_StaticPlugin` would gain the same entries.
- `getDefDesc` and its eight or so callers (graph view, node controls, plugin browser, the
  port queries added for `graphdef.x`) describe a def's ports at its default arguments, with a
  per-node query for an actual instance.
- `replaceNode` needs identical port types, so it works between nodes created with the same
  arguments.
- Graph defs: an inner node takes arguments, either constants or the graph def's own, which
  gives parameterised subgraphs. Link checking then happens at instantiation for links on a
  dynamic axis.

## Effect on the ugen library (milestone 4)

With Tier 2 the library is one plugin per ugen for any channel count, in place of width
variants, with the mono and stereo bodies inside the same plugin, and the silent fold when a
wide source meets a narrow ugen goes away.

Without Tier 2, milestone 4 ships widths 1 and 2 and the names change later.

## Suggested order

Changed after step 4 (Tier 2 on the voicer form was tried and set aside):

1. Tier 0 and Tier 1. Done.
2. Tier 3, narrowest slice first: one dynamic dimension, elementwise operations and
   broadcasting only. That covers what Tier 2 was for. Its own design document first.
3. Alongside it, measure a few representative ugens (a biquad, a phasor-based oscillator, a
   waveshaper) at N = 1, 2, 3, 4, 8 in the fixed and the general form, to set which small
   counts get a specialised body.
4. The ugen library on top.
5. The rest of Tier 3 as the library needs it: first where a ugen mixes across channels.

## Side notes from the reading (unverified)

- `_appendCastNode` (`synthc/passes.x:550-566`) pushes `ctx.chans` but not `ctx.shape`; the
  shape pass rerun then writes `ctx.shape[n]` for those nodes. Worth a look.
- The flat-layout test exists twice, in `paramgroups.x` (`flatVoiceLayout`) and in `genCpp`
  (`codegen.x` about 6580), and the second has an extra condition, so they can disagree.
- `` `cgVoiceChans`` is set in three places in `codegen.x` and never read.
- `annotateRecurrences` runs only in the dump pipeline, so the dump's recurrence strategy is not
  necessarily what codegen does.
- The `fxMultiTap` comment in `effects.x` still says channel counts must be powers of two.
