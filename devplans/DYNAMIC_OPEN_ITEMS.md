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

1. **Buffers in precompiled ugens.** Required. The compiler's part is done (2026-12-20). Left:
   a graph def exposes its inner nodes' buffers and banks by name (milestone 4 of
   `SUBGRAPH_PLAN.md`).
2. **Interpolation kind is an argument, not a suffix** (decided 2026-12-21, replacing the
   earlier plan of a suffix per kind). The author writes `comb`, `alpas` or `delay` with an
   `interp` argument, in either front end. No new suffixes are added.
   - Kept as they are: `combn/l/c`, `alpasn/l/c`, `delayn`, `delayc`.
   - `comb` and `alpas` take `interp` today (default lagrange). To add: `delay(x, delayTime,
     maxDelayTime, interp)` beside them.
   - A precompiled def cannot take the kind at run time (an instantiation argument is a
     size), so the library builds one def per kind under internal names, and the `G` wrapper
     picks the def from the argument.
3. **`chain` needs nothing.** It calls a function that makes ugens, n times, in the host
   language. It composes ugens; no count is passed to any ugen. (An earlier note listed it
   with ugens whose node count depends on a size. That was wrong.)
4. **`pink` over one row of dice.** Done (2026-12-20).
5. **Two front ends** (decided 2026-12-21). `graphdef.x` keeps its own signal type `G` and
   wrappers; a `fn() S { ... }` is not lowered to a graph def. The two are consumed
   differently: an S is type-inferred, a G's types are known when it is made. Not every S
   needs a G, and some G's have no S. One shared design would leak each side's needs into
   the other, and would have to guess at future requirements of both. So `live` needs its
   own path for graph defs (milestone 5).
6. **A `G` carries its shape** (decided 2026-12-21): a node, a port and a `Shape`. Each
   wrapper computes its output shape from its inputs' shapes by the rule synthc uses (lcm per
   dimension, `Dim`s allowed), which is what sizes a node from its inputs.
7. **Generated plugins mark constant outputs.** Done (2026-12-21). An output is reported
   constant for the block when its value is computed with no state (unary, binary, compare
   and cast operations, reductions, channel operations, select) from inputs constant this
   call, and from values fixed between calls (init, reset). It is decided at run time from
   the inputs' own flags, since a library ugen's inputs are plain inlets, audio rate. The
   flag means "one value since the start of the block" (a later call of the same block
   clears it if the value moved), and `version` is bumped whenever the value differs from
   the last constant one reported (`codegen.x`, `genConstOutFlags`; `TZPL_FORMS=noconstout`
   turns it off). `forms_equiv --constout` checks that a reported output is constant and its
   version moves with it, over the dump corpus and the general bodies; 68 of 277 corpus
   synths report one with their inputs held. Benchmark `ctlpair` (a control times 1.5
   feeding a resonant lowpass's frequency): 0.091 ms per pair-second, against 0.447 without.
   For the saving, the input fed must be a control (it has a spec), so that what depends on
   it is a parameter group: the library's parameter inputs are to be controls.
8. **Library def names are protected** (decided 2026-12-21). Defs are matched by name only,
   so a user's `defSynth(fn, "lpf")` would replace the library's `lpf` (or, without a
   compiler, silently resolve to it). The mechanism is open: the plan proposes a reserved
   prefix that `defSynth` refuses except when generating the library, hidden by the wrapper
   module. Milestone 4.
9. **One configure builds everything** (decided 2026-12-21): the library's generated C++ is
   checked in, with a test that regenerates it and fails on any difference, so no build needs
   a host `tzpl_app` first, and iOS and web builds use the same sources. Milestone 4.

## The compiler: still refused for a size that is an argument

| What | Why | Needed by |
|---|---|---|
| A note parameter with a symbolic number of columns | The front end needs the number | Not known to be needed |
| A `for_` count that is a size | The count is a number in the graph | Not known to be needed |
| `debug` of such a signal | Not written | Not known to be needed |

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

## Left by the census fixes

Every fault the census found is fixed (`UGEN_CENSUS.md`). Left:

- **A bank swapped under a held note.** The voice reads the new bank's audio at once, but
  what it latched at note-on stays: root key and sample rate (so the playback rate), loop
  points and length. To look at: keep the old bank until the last note that uses it ends.
  The engine frees it right after the swap now (`ReplaceSampleBankCmd`), so it would have to
  count the voices still on it.
- **A maximum delay that depends on a signal with no known range is refused.** Bounds are found
  through arithmetic, `clip`, `select` and the common functions, not through a recurrence such
  as a lagged control. `combn`, `delayn` and `alpasn` take only a fixed delay time
  (`Rate.init` at most), so this applies to a `delayVar` written by hand.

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

The front end, shapes and input rates were settled on 2026-12-21 (items 5 to 7 above).

- **Feedback: deferred.** The engine already does what Audulus does: the silo, and a
  subgraph inside itself (`tzpl_subgraph.cpp`, `sccLen`), find strongly connected
  components and run each a sample at a time, the closing connection a sample late
  (`feedbackMode` sample), or a block at a time (`block`, as SuperCollider's `LocalIn`).
  What is left: a loop between nodes may not give the fused def's samples exactly.
- **A census.** Done on 2026-12-19: `UGEN_CENSUS.md`, run by
  `integration-tests/ugen_census/run.py`. 566 of 572 entries compile every way tried and match
  the def with the size written in; the other 6 are not faults.

## Small checks left in the study (unverified side notes)

- The flat-layout test exists twice (`flatVoiceLayout` in `paramgroups.x`, and in `genCpp`),
  and the second has an extra condition, so they can disagree.
- `` `cgVoiceChans`` is set in three places in `codegen.x` and never read.
- `annotateRecurrences` runs only in the dump pipeline, so the dump's recurrence strategy
  is not necessarily what code generation does.
- The `fxMultiTap` comment in `effects.x` still says channel counts must be powers of two.

These were written before Tier 3; some may have been fixed in passing.
