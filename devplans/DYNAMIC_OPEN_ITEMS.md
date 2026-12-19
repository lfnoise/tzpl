# Dynamic sizes: what is still open

Collected on 2026-11-18 from `DYNAMIC_SHAPE_STUDY.md`, `DYNAMIC_SHAPE_ABI.md` and
`DYNAMIC_DIMS_DESIGN.md`, after step 8 of the design. Those three documents record what was
built and why. This one is the single list of what was left unresolved in them, plus the
decisions about the ugen library made since. An item leaves this list when it is done or
dropped.

The ugen library itself is milestone 4 of `SUBGRAPH_PLAN.md`, and the live module is
milestone 5. They are listed here only where the dynamic-size work left a question for them.

## Principle for the ugen library

SuperCollider has precompiled unit generators and a way to compose them into graphs. So
anything SuperCollider can do with them, Tzopilotl should be able to do with a library of
precompiled ugens and graph defs. A ugen that "does not fit" a compiled def is a gap to
close, not a reason to leave it out.

## Decided, not yet done

1. **Buffers in precompiled ugens.** Required. Two parts:
   - synthc: buffer and sample bank reads in a def whose channel count is an argument
     (refused today; the read has a channel count of its own);
   - engine: a graph def exposes its inner nodes' buffers and banks by name (milestone 4
     of `SUBGRAPH_PLAN.md`).
2. **Interpolation kind is part of the ugen's name**, as in SuperCollider (`combn`, `combl`,
   `combc`). No def takes the kind as an argument.
   - Exists: `combn/l/c`, `alpasn/l/c`, `delayn`, `delayc`.
   - To add: suffixes for lagrange and sinc on each family, and the same for `osc` and the
     other interpolating readers. `delayl` is also missing.
   - Open: the two suffix letters. `comb` and `alpas` without a suffix are lagrange today;
     whether the unsuffixed names stay as an alias is also open.
3. **`chain` needs nothing.** It calls a function that makes ugens, n times, in the host
   language. It composes ugens; no count is passed to any ugen. (An earlier note listed it
   with ugens whose node count depends on a size. That was wrong.)
4. **`pink` rewritten over a matrix.** `pink(n)` makes one `_pink1` generator a channel and
   joins them, so its node count depends on the size and it cannot take an argument. Rewrite
   it as one generator whose dice are a `chans` by 16 matrix, with one draw a channel.
   - Not checked: that `at` and `put` take an index a channel along the last axis of a
     matrix (each channel rerolls a different die), in fixed code and in the general body.
   - The output must stay the same per channel as today's for a given seed, or the
     measured spectrum (`pink_spectra_analysis` in the project notes) needs remeasuring.

## The compiler: still refused for a size that is an argument

| What | Why | Needed by |
|---|---|---|
| Buffer and sample bank reads | The read has its own fixed channel count | Item 1 above; `osc`, the wavetable oscillators, the sample players |
| `stride` along a symbolic length | The length is a quotient rounded up, not a polynomial; needs an atom of its own, as `lcm` has | 6 uses in `common_ugens.x`, 2 in `effects.x`, 5 in `wavetables.x`; which are along a symbolic axis is not checked |
| A note parameter with a symbolic number of columns | The front end needs the number | Not known to be needed |
| A `for_` count that is a size | The count is a number in the graph | Not known to be needed |

A def that uses one of these can still be given listed sizes (`defSynth(fn, name, sizes)`).

## The compiler: other loose ends

- **The stand-in voice count.** Where a voice count picks the form of the code, a symbolic
  count answers as 20 does (`cgVoiceStandIn`). The guard that the number is never written
  is a test (`run_dyn_voices_test.sh` generates the corpus at 20 and 28 and compares the
  text), so a user's own def is no longer checked when it is compiled. Two ways to close it:
  keep the two-run comparison behind a debug flag, or make each form decision symbolic so
  there is no stand-in.
- **A reused voice's spectral chain starts empty.** Step 8 gave each voice its own rings
  and clears them at note on. Run-time delay lines in a voice keep their tail. Which is
  wanted for a spectral chain was my choice and has not been confirmed.
- **`defSynthArgs`** (a graph function of `[Int]`, variants only) is still there beside
  `arg` and plain `defSynth`. Keep or retire: not decided.
- **`replicate`** (Tier 2 on the voicer form) is set aside in `git stash@{0}`. Drop the
  stash once nothing more is wanted from it.
- **Bodies for 1 and 2 by default.** Nothing adds them; the author lists every size. The
  library needs a rule for which ugens get them (see performance, below).

## Not verified (from the design)

- **Run-time strides in the operations along an axis** against literal ones: step 6
  measured whole defs (1.5 to 4 times slower for reductions and copies), not this alone.
- **Random sources give channel c the same stream at every size.** The corpora compare
  noise defs with their fixed builds at each size and pass, which is the property the
  comparison needs. It has not been checked as a statement about one def at two sizes.
- **The canonical form of a size decides every equality the shape rules ask.** The error is
  one-sided ("different" can be wrong), and such a case becomes a condition checked at
  `newNode`. So nothing wrong is generated, but a def that can never be instantiated is
  found late.

## Performance

The list is "Step 9: performance to revisit" in `DYNAMIC_DIMS_DESIGN.md`; it is not
repeated here. Two things to add:

- **Order.** For the ugen library, "ports without block buffers" comes first. Library ugens
  are small defs, so the 3 to 5 ns a sample that the block buffers cost is paid by every
  node, and is most of the cost of a small one at widths without a body of their own.
- **From `DYNAMIC_SHAPE_ABI.md`, step 3:** folding the sum over voices into the voice loop
  was never tried. The voice-group form of `replicate` was not profiled, and no longer
  needs to be.

## Engine, ABI and the live module

- **A fixed voiced def's `voices` limit does not reach through a graph def.** The voicer is
  the outer node's, so `defineGraph` refuses it. A voiced def that sizes itself works.
  Milestone 4 has "voiced graph defs".
- **A live proxy cannot pass arguments.** A proxy compiles its own def at the width `ndef`
  was given. With the library, `ndef`'s width becomes an argument and `reshape` makes a new
  node in place of a compile (milestone 5).
- **Value arguments.** An instantiation argument is a size (decision 4 of the ABI design).
  A maximum delay time or an index for `at` is not one. The plan says "a def per choice or
  an init-time input"; which, for each case, is not decided. The interpolation kind is
  settled (item 2).

## Questions for the ugen library that the dynamic work raised

- **One front end or two.** The plan gives `graphdef.x` its own signal type `G` and
  generated wrappers. The alternative: the same `fn() S { ... }` either compiles with
  synthc or is lowered to a graph def, each library ugen recording one call node in place
  of its primitives, with its output shape found by running its body on stand-in inputs.
  That keeps one dialect and lets `live` work unchanged. Not prototyped; not decided.
- **Shapes in a graph def.** A `G` is a node and a port index. Either route above needs the
  shape of each signal so a node can be sized from its inputs (their lcm, a `Dim`).
- **The rate of each ugen input.** A filter's frequency as an audio input costs
  coefficients every sample whenever it moves. What the engine offers between nodes besides
  audio rate has not been checked.
- **Feedback.** Between ugens in a graph def it runs a sample at a time, or a block late.
  A block late matches SuperCollider's `LocalIn`; neither matches the fused def exactly.
- **A census.** Wrap every library ugen as a def with a `chans` argument, compile, and
  record what is refused and why. Not done; the tables above are from reading and a grep.

## Small checks left in the study (unverified side notes)

- `_appendCastNode` (`synthc/passes.x`) pushes `ctx.chans` but not `ctx.shape`.
- The flat-layout test exists twice (`flatVoiceLayout` in `paramgroups.x`, and in `genCpp`),
  and the second has an extra condition, so they can disagree.
- `` `cgVoiceChans`` is set in three places in `codegen.x` and never read.
- `annotateRecurrences` runs only in the dump pipeline, so the dump's recurrence strategy
  is not necessarily what code generation does.
- The `fxMultiTap` comment in `effects.x` still says channel counts must be powers of two.

These were written before Tier 3; some may have been fixed in passing.
