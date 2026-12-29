# Design: dynamic dimensions in synthc (Tier 3)

Tier 3 of `DYNAMIC_SHAPE_STUDY.md`: any dimension of any signal is either a number or a
symbolic expression of the def's instantiation arguments, as a dimension in Eigen is fixed or
`Dynamic`. One compiled def then runs at any sizes, with its state sized when the node is
made. The ABI and engine side exist (`DYNAMIC_SHAPE_ABI.md`, steps 1 to 3). This document is
the synthc side.

## Status

Steps 0 to 8 are built: vector loops at any channel count for fixed defs; `Dim` in the
front end; symbolic sizes through synthc's analysis; the general body, which plain
`defSynth` builds and the engine plays at any arguments, for elementwise graphs and for
state (delays, recurrences, random draws), reductions and the operations along an axis;
around it specialised bodies for listed sizes, static plugin export, and graph defs that
pass arguments through and size their inner nodes by arithmetic on them; voicers whose
voice count, channel count or both are arguments; and control flow and `spectralChain`
over such sizes, in a voice too. `stride`, and buffer and sample bank reads, followed
on 2026-12-20. A note parameter of a symbolic number of columns is still refused. What is left is step 9 (performance) and the ugen library.
Everything still open, here and in the two earlier documents, is listed in
`DYNAMIC_OPEN_ITEMS.md`.
Second version. The first proposed inferring dimensions
from two stand-in runs and restricted a dynamic dimension to elementwise use. Both are
dropped: dimensions are symbolic values in the front end, any number of them, with arithmetic,
and the restrictions that came from not having that arithmetic are gone. What is left of the
restrictions is an order of implementation, not a rule of the design.

## What it looks like

```
-- n independent filters; in, freq and out are n wide
fn lpfN() S {
    let n = arg("chans", 2);
    inlet(FLOAT32, n, "in") lpf(control("freq", espec(20.0, 20000.0, 1000.0), n)) outlet
}

-- the output has half the channels of the input: adjacent pairs summed
fn pairSum() S {
    let n = arg("chans", 2);
    inlet(FLOAT32, n, "in") reshape([n // 2, 2 asDim]) sum(1) outlet
}

-- one input takes twice as many channels as the other
fn ringPairs() S {
    let n = arg("chans", 1);
    inlet(FLOAT32, n * 2, "in") reshape([n, 2 asDim]) * inlet(FLOAT32, n, "mod") reshape([n, 1 asDim]) outlet
}

-- two arguments: an ins by outs matrix mixer
fn matrixMix() S {
    let i = arg("ins", 2);
    let o = arg("outs", 2);
    inlet(FLOAT32, [i, 1], "in") * control("gain", lspec(0.0, 1.0, 0.0), [i, o]) sum(0) outlet
}

-- voices by channels
fn poly() S {
    let c = arg("chans", 2);
    voicer(arg("voices", 8), fn() S {
        sinosc(noteParam("freq", espec(20.0, 20000.0, 440.0)) * control("ratio", lspec(0.5, 2.0, 1.0), c)) * gate()
    }) sum(0) outlet
}

lpfN defSynth("lpfN") await;
newNode("lpfN", 100, [5]);
newNode("matrixMix", 101, ["ins": 6, "outs": 4]);
```

`arg(name, default)` is the word `graphdef.x` already uses for a graph def's argument. It
returns a `Dim`. A list of dimensions is a `[Dim]`, so a number in one is coerced: `[n // 2, 2 asDim]`
(`n // 2` is already a `Dim`).

## `Dim`: a symbolic integer

A `Dim` is a polynomial in atoms with rational coefficients, kept in a canonical form, so that
two `Dim`s are the same size at every instantiation exactly when they are the same value.

| | |
|---|---|
| Atom | An argument (`arg`), a least common multiple that could not be reduced (`lcm(chans, 2)`, below), or a quotient rounded up (`ceilDiv(chans, 2)`) |
| Term | A rational coefficient and a sorted list of atoms |
| `Dim` | A sorted list of terms. A plain number is a `Dim` with one term and no atoms |

Operators, overloaded for `Dim` with `Dim` and `Dim` with `Int`:

| | Result | Condition recorded |
|---|---|---|
| `a + b`, `a * b` | Polynomial sum and product | None |
| `a - b` | Polynomial difference | `a >= b`, unless it is known |
| `a // k` | Coefficients divided by k | `k` divides `a`, unless every coefficient already divides |
| `a // b` | Polynomial quotient when exact | Refused when not exact |
| `lcm(a, b)` | Reduced where it can be, else an `lcm` atom | None |
| `a == b` | Structural: are they the same size always | None |

- **Conditions** are the def's constraints on its arguments ("`chans` is even", "`ins` is at
  least 2"). They are collected while the graph is built, deduplicated, and compiled into the
  plugin's `shapes` function, which already exists to validate arguments. `newNode` with
  arguments that break one is refused with the engine's existing error path.
- **A `Dim` of numbers only is a number.** Every operation folds. A graph with no `arg` goes
  through exactly today's code and must produce today's C++ byte for byte.
- **Asking for the number** (`n value`, needed to build a list of n nodes or to loop n times in
  Tzopilotl) succeeds for a number and fails for a symbolic `Dim` with a message naming the
  argument. This is the structural limit the study describes (the number of nodes in a graph
  cannot depend on an argument); Eigen has the same one. A def that hits it can still be
  built for listed sizes, as `defSynthArgs` does now.
- **The size as a signal:** `n sig` is a node whose value is the dimension, set when the node
  is made. `x sum / n sig` is a mean over a dynamic axis.
- `Shape.dims` holds `Dim`s. `AsShape` gains `[Dim]` and `Dim` itself (a row of that many
  channels). The library functions that take a count (`white(chans)` and the like) all have
  a form taking an `AsShape`, so a `Dim` goes where the count went and they did not change.

## Shape rules with symbolic dimensions

Every shape rule in `types.x` is arithmetic on dimensions, so every one has a symbolic form.

| Operation | Result dimension | Conditions |
|---|---|---|
| Elementwise (unary, binary, compare, select, cast) | Broadcast, per axis (next section) | See below |
| `reduce`, `scan` along an axis | The axis goes away, or stays | None |
| `at`, `put` along an axis | The axis goes away; the index wraps at the run-time size | None |
| `take(k)`, `drop(k)`, `slice(off, len)` | `k`, `n - k`, `len` | `n >= k`, `n >= off + len` |
| `stride(k)` | `ceilDiv(n, k)`: exact where `k` is known to divide `n`, else an atom | None |
| `stutter(k)`, `ncyc(k)` | `n * k` | None |
| `rotate`, `reverse`, `permute` | The same dimensions, reordered for `permute` | None |
| `reshape(dims)` | `dims`; a `-1` entry is `chans // known` | The products are equal; decided symbolically, else a condition |
| `join` along an axis | The sum of the inputs' sizes | The other axes agree |
| `stack` | A new axis of the number of inputs | The inputs agree |
| `voicer(v, body)` | `v` in front of the body's shape | None |
| Delays, random sources, inputs, constants | As declared | None |

The arguments `k`, `off`, `len` may themselves be `Dim`s: `x take(n // 2)`.

What a dynamic axis cannot do is hold a list of per-channel constants written out in the graph
(`[1.0, 1.01] vec` has two elements). It can be broadcast against one.

## Broadcasting

The rule is the least common multiple per axis, for fixed and symbolic dimensions alike:
2 channels against 3 gives 6, and `n` against 2 gives `lcm(n, 2)`. Nothing is refused and
no condition is recorded.

An earlier version of this design used a sub-multiple rule for symbolic dimensions (one size
must divide the other; the result is the larger). It was dropped for these reasons:

- **A def with arguments must behave as the same def written with the numbers.** With two
  rules it does not: 3 against 2 is 6 in a fixed def and refused in one with arguments.
- **Specialised bodies are that fixed def.** A specialised body at `n` = 3 would give 6
  channels where the general body refused the same arguments.
- **Strictness is available by declaration.** An author who wants odd sizes refused writes
  `n multipleOf(2)`, which records the condition and makes `lcm(n, 2)` plain `n`.

`lcm` in `dims.x`:

| `a` against `b` | Result |
|---|---|
| Equal, or one is 1 | The other |
| Two numbers | Their lcm |
| One known to divide the other (`n` and `2 * n`; 2 and an `n` declared `multipleOf(2)`, or already divided by 2) | The larger |
| Anything else | An atom, `lcm(2, n)`: an ordinary `Dim` for further arithmetic |

The atom holds a set of sizes in canonical order, so it is commutative, associative and
idempotent: `lcm(lcm(n, 2), 3)` is `lcm(6, n)`, and `lcm(lcm(n, m), m)` is `lcm(n, m)`.
In the general body it is one more integer computed when the node is made.

Where a later operation needs `lcm(n, 2)` to be `n` and the def has not said so, that
equality is recorded as a condition and checked at `newNode`.

## One channel

A dimension of 1 broadcasts the same whether the signal is a row of one or a scalar, and the
engine's connection rule (`broadcastsTo` in `shared/tzpl_shape.hpp`) compares dimensions only,
not rank. So nothing in the design depends on it. A port with a symbolic dimension reports
that axis at every size, 1 included, from every body.

## What the general body is

One body for all argument values. Every distinct symbolic `Dim` that the code needs becomes an
integer in the instance, computed once from the arguments.

**Instance and allocation**

- `<name>_shapes(args, ins, outs)`: checks the conditions and the resource limit, writes each
  port's dimensions. It exists today for the voice count.
- `<name>_allocArgs`: evaluates each needed `Dim` into a field (`d0`, `d1`, ...), and each
  needed channel count (a product of dimensions) into a pair: the count `c`, and `cp`, the
  count rounded up to a multiple of 4.
- **All state sized by a symbolic dimension is allocated here**, not in the struct: recurrence
  and delay state, random-generator state, parameter-group version arrays, block buffers,
  voice state. Arrays that are locals of `process` today become scratch members. Step 3 does
  all of this for the voice count; the mechanism is general, and the voice count becomes one
  argument among others.
- One block, with members as offsets into it, keeps a node's state contiguous. Step 3 uses
  one allocation per member; which is faster is a measurement.

**Loops**

- A loop over `c` channels runs `for (i = 0; i < cp; i += 4)` over vector operations, with no
  tail. The padding lanes compute on zeros and are not read.
- Padding is on the flattened count, not per axis, so a `{voices, chans}` signal pads once and
  row-major indexing by axis is undisturbed.
- Anything that faces the host runs to `c`: port channels, the parameter-group scan, gather
  and scatter.
- Direct port access: a fixed def reads `r_in0[i][bi]` through the port's channel-pointer
  table. Proposal: the instance holds its own table of `cp` pointers for such a port, the
  first `c` copied from the port at each `process`, the rest pointing at a zero block (inputs)
  or a scratch block (outputs). No samples are copied.

**Indexing by axis**

- Operations that work along an axis (`reduce`, `scan`, `at`, `put`, `take`, `rotate`, a
  broadcast between different shapes) use strides computed from the `d` fields in place of
  literal strides.
- A broadcast from a narrower operand is one of: nothing (same `Dim`), a value hoisted out of
  the loop (size 1), or an index table filled in `allocArgs` (anything else). Today's fixed
  code already has the table form (`bmap`), written out as a literal.
- Reductions take run-time sizes (`reduce_rows_n` exists from step 3).

**Where a count picks the form of the code today**

The study lists these. With `Dim` the rule at each is: a number takes today's choice, a
symbol takes the general one.

| Decision | For a symbolic dimension |
|---|---|
| Loop form | Vector loop over `cp` |
| Recurrence block forms (scan and state-space, 1 to 3 channels) | The per-channel form. The block forms stay in specialised bodies. |
| Flat or per-voice-struct voice layout | Flat arrays indexed `voice * chans + c` with run-time `chans` |
| Loop merging and cuts | Loops over the same `Dim` merge. Different `Dim`s do not. |
| Constants materialised per channel | A fill at `init` |
| Unrolled per-channel initialisation | A loop |
| Template arguments (`reduce_rows<R, C>`, `scan_at<S>`) | Run-time variants |

**Specialised bodies**

A tuple of argument values compiled with the numbers substituted: `arg` returns a number, the
`Dim`s fold, and the body is an ordinary fixed def with every optimisation. The plugin holds
them beside the general body and `newNode` picks (`genVariantPlugin`, step 1 and 3).

- For a general def the author lists the tuples, as now.
- The ugen library lists 1 and 2 for the math operators and common ugens.

## Two findings from today's generated code

**1. For a fixed count that is not a power of two, the count appears only as literals.** The
same seven graphs compiled at 11 and at 13 channels differ in: state array sizes, version
array sizes, block-buffer row strides, loop bounds, local copies of state, unrolled
initialisation, template arguments, and port shapes. So the general body does not need new
kinds of code for elementwise graphs; it needs those places to take a field.

**2. Vector operations over channels were used only at power-of-two counts.** The width
rule (`_simdWidthForCount`) accepted any multiple of 4, but `_loopHasSimdDisqualifier` then
rejected every count that is not a power of two, because the vector forms indexed a narrower
operand with a power-of-two mask. That was left from block-engine milestone 4, which made
shapes exact and kept the vector forms as they were. Nothing rounded up.

Step 0 changed this. ns a sample per channel, best of 3, before and after:

| channels | 3 | 4 | 5 | 8 | 11 | 12 | 13 | 16 | 20 |
|---|---|---|---|---|---|---|---|---|---|
| lpf, before | 0.40 | 0.66 | 0.81 | 0.34 | 0.64 | 0.26 | 0.94 | 0.21 | 0.27 |
| lpf, after | 0.39 | 0.66 | 0.59 | 0.37 | 0.28 | 0.26 | 0.25 | 0.21 | 0.22 |
| sinosc, before | 2.26 | 0.87 | 2.19 | 0.57 | 2.19 | 2.38 | 2.19 | 0.54 | 2.52 |
| sinosc, after | 0.99 | 0.90 | 0.89 | 0.58 | 0.59 | 0.55 | 0.66 | 0.53 | 0.55 |
| tanh shaper, before | 1.57 | 0.85 | 1.67 | 0.85 | 1.58 | 1.66 | 1.61 | 0.85 | 1.66 |
| tanh shaper, after | 0.72 | 0.86 | 1.32 | 0.85 | 0.95 | 0.86 | 1.05 | 0.85 | 0.92 |

A padded count is rounded up to the next multiple of 4, not the next power of two, and
costs the full-vector rate times padded over real channels: 9 channels pay for 12 (the
shaper at 9 measured 1.16, and 0.86 x 12 / 9 is 1.15).

## Step 0 as built

- **Any multiple of 4 takes the vector loop.** A narrower operand is read through its
  broadcast: a mask (a power of two), a remainder, whole vectors where its count is a
  multiple of 4, or a channel table lane by lane where the broadcast is along another axis.
- **Any other count of 3 or more is rounded up** (`_padChans`), the last vector padded:
  - Per-channel arrays (state, temporaries, constants, inline delay lines) hold the padded
    count. Block buffers already did.
  - A port read or written directly gets a pointer table of the padded count, built at the
    top of `process`: the host's pointers, then a block of zeros (inputs) or a scratch block
    (outputs). This is the channel-pointer table proposed above, in its fixed form.
  - Run-time delay lines: the padding lanes share one extra ring.
  - Random draws are skipped in padding lanes, so each channel's stream is the serial loop's.
- **Not padded:** a loop with an operation along the channels (`take`, `drop`, `reshape`,
  and the ones with their own loops); a 3-channel loop where vectors along the samples
  already apply, or whose temporaries are stored a channel at a time; flat voice loops, which
  still split their index with a shift and a mask and so need powers of two.
- **Three faults in the existing vector forms** turned up and are fixed: a column against a
  matrix was read as a wrap of the index (wrong at 8 channels too); a narrower input in a
  serial loop on port rows was indexed with the wrong precedence; a multichannel buffer
  write in a vector loop did not compile.
- **Test:** `integration-tests/synthc_dump/widths.x`, 117 graphs at 3, 5, 6, 8, 11 and 12
  channels, compared with their serial forms by the forms equivalence test.

## Step 1 as built

- **`lang/modules/dims.x`:** `Dim`, its canonical form and arithmetic, `arg`, `multipleOf`,
  `lcm`, the conditions (`DimCond`), and evaluation at argument values
  (`eval`, `brokenCondition`), which is what a node's making will do.
- **One `Shape` type.** Its dims are `Dim`s. A shape of numbers behaves as before.
  `dimAt`, `chans`, `strides` and the other functions returning an `Int` ask for the number
  and fail for a symbolic size; synthc reads sizes only through them. So a symbolic size
  reaching code that has not been converted fails there, which is the mechanism step 2
  relies on.
- **The graph carries** the def's arguments, in the order `arg` first named them, and its
  conditions (`SignalGraph.dimArgs`, `dimDerived`, `dimConds`).
- **synthc refused a def with arguments** at import; step 2 moved that to code generation.
- **Left for later steps:** the counts in channel operations (`take(n)`, `reshape`) are
  still numbers, with step 6; `n sig` needs a node and comes with step 3; `graphdef.x` has
  its own `arg`, and a file importing both modules with `*` gets one of the two (a type
  error where it is the wrong one), until graph defs take `Dim`s in step 5.
- **Tests:** `lang/tests/dims/dim_algebra.x`; `integration-tests/run_dim_shapes_test.sh`.
  The generated C++ of the whole corpus is byte-identical to step 0's.

## Step 2 as built

- **Channel counts in the IR are `Dim`s** (`ctx.chans`, a loop's and a delay's count), next
  to the shapes. Code that needs a number reads it through `nchans`, which fails for a
  symbolic count. The code generator reads every count that way (about 220 places), so
  step 3 converts them one use at a time and anything not converted refuses.
- **The shape rules compute on `Dim`s** (`types.x`): elementwise broadcast (lcm), `at`,
  `put`, the axis operations, `join`, `stack`, `permute`, `reshape`, reductions, the
  spectral frame. Where a rule needs two sizes equal and cannot show it, it records the
  equality (`requireEqual`) and goes on; for two numbers that differ it is the error it was.

  | Operation on a length `a` | Result | Condition recorded |
  |---|---|---|
  | `drop(n)` | `a - n` | `a >= n + 1` |
  | `stutter(n)`, `ncyc(n)` | `n * a` | None |
  | `reshape([-1, k])` of `c` channels | `c / k` by `k` | `k` divides `c`, unless known |
  | `reshape` to a full list of dims | Those dims | Their product `== c`, unless known |
  | `join` of `a` and `b` along an axis | `a + b` | The other dims equal, unless known |
  | `stack` of shapes | A new axis | The shapes equal, unless known |
  | `stride(n)` | `ceilDiv(a, n)` | |

- **Form choices that looked at a count** now have an answer for a symbolic one, the one
  that holds at every size: a recurrence runs channel-vector, never as a state space per
  channel; a voicer whose per-voice count is symbolic is not laid out flat (step 7 builds
  it in the per-voice-struct layout).
- **The rest of the analysis needed no change**: cuts, trees, loops, parameter groups,
  cycles and rates do not depend on sizes beyond comparing them, and a narrower operand is
  one whose count is different and divides its consumer's.
- **The analysis dump** shows a def's arguments and conditions (`ARG`, `COND`) and symbolic
  sizes wherever a size is printed. Fixed defs' dumps are unchanged.
- **Code generation refused a def with arguments**, after the whole analysis had run on it;
  step 3 replaced that with a list of what is not compiled yet.
- **Tests:** `integration-tests/synthc_dump/dims.x`, 34 defs with arguments covering the
  rules above, control flow, a voicer and a spectral chain, with their dump as a golden.
  The compiling modes of the corpus pass over them. The generated C++ of the fixed corpus
  is byte-identical to step 1's.

## Step 3 as built

A def with arguments whose nodes are elementwise (inputs, outputs, constants, unary and
binary operations, compares, casts, select) compiles to one body for every value of the
arguments. `defSynth` builds it as it builds any def, and `newNode(def, id, args)` makes a
node of it.

- **Sizes are instance fields.** Each distinct symbolic size the code uses gets `nd<k>` and
  `nd<k>p` (rounded up to 4), computed from the arguments in `<name>_allocArgs`. An unreduced
  lcm is computed there by `dim_lcm`.
- **Memory sized by them is allocated there too:** the ports' row buffers, block values,
  temporaries read across loops, parameter-group caches, channel tables.
- **A loop over a symbolic count** is vectors of 4 to the padded field, with no tail:
  `for (i = 0; i < p->nd0p; i += 4)`. A loop the vector forms do not cover is serial to the
  count itself.
- **An operand in such a loop** is the loop's own count (a vector load), one channel (a
  splat), or a broadcast. A row of a count written as a number wraps by that number; any
  other broadcast reads a channel table of the padded count, filled by `broadcast_map`
  when the node is made.
- **Ports** of a symbolic width go through interleaved row buffers of the padded width,
  moved with register transposes (`portToBlock`, `blockToPort`). This replaces the
  pointer-table proposal above for the general body: the rows are padded already.
- **`<name>_shapes`** checks each recorded condition and writes the port shapes; a broken
  condition returns `tzpl_errChanMismatch`, and the engine's existing path refuses the node.
  `load()` describes the ports at the default arguments.
- **A def with its sizes written as numbers** decides its conditions at definition: a
  broken one is an error of the def. So the same graph function is refused for the same
  values either way, when built with numbers or when a node of the general body is made.
- **What is not compiled yet is named**, per node, before any code is generated:
  "delay_write over a size that depends on an argument is not compiled yet".

ns per sample for the whole def, general body against the same def with the size written in
(best of 3):

| channels | 1 | 2 | 4 | 5 | 8 | 12 | 13 |
|---|---|---|---|---|---|---|---|
| shaper (`in * drive` tanh), general | 3.4 | 3.5 | 3.7 | 6.5 | 6.9 | 9.8 | 12.7 |
| shaper, fixed | 0.6 | 1.3 | 3.1 | 5.9 | 6.4 | 9.5 | 12.9 |
| matrix by a row, general | 3.9 | 4.0 | 7.4 | 10.6 | 14.9 | 21.2 | 24.9 |
| matrix by a row, fixed | 1.3 | 3.4 | 7.0 | 10.2 | 13.4 | 20.2 | 24.6 |
| matrix by a column, general | 3.8 | 4.0 | 7.3 | 10.7 | 14.1 | 21.5 | 25.5 |
| matrix by a column, fixed | 1.3 | 3.3 | 6.1 | 9.1 | 12.6 | 19.2 | 24.3 |
| one multiply by a pair of constants, general | 1.3 | 1.3 | 1.4 | 3.3 | 2.5 | 3.4 | 7.4 |
| one multiply by a pair of constants, fixed | 0.1 | 0.1 | 0.3 | 1.1 | 0.6 | 0.9 | 2.2 |

(Measured on a quiet machine; best of two runs of best of 3.)

- **From 4 channels up, a graph with real work is mostly within 3 to 12 percent of the
  fixed code,** and up to 20 percent at 4 to 8 channels for a matrix by a column. The run-time bound and the size fields cost little.
- **At 1 and 2 channels the general body costs about 3.5 ns where fixed code costs 1:** it
  runs a padded vector of 4. This is what the specialised bodies for 1 and 2 are for (step 5).
- **A graph with almost no work pays for moving its ports** into rows and back (2 to 3
  times the fixed code, which reads and writes such ports in place). Not addressed yet.

Tests: `run_dim_bodies_test.sh` builds the general bodies of `synthc_dump/dims.x` (13 so
far) and the same defs with numbers written in at nine argument tuples, and requires the
same samples, or a refusal on both sides. `run_dim_args_test.sh` goes through the engine:
`defSynth`, port shapes for given arguments, nodes at 1, 2, 5, 13, 6, 4 by 5 and 2 by 7
channels, an odd size refused by a def that takes even ones, and a render.

A fault in the language VM turned up on the way and is fixed: a register handed out again
could keep the type of its earlier tenant, so the hidden index of a `for` over an array was
listed in stack maps as an object and the collector traced an integer
(`lang/tests/gc/for_index_stale_reg_type.x`). `TZPL_PANIC_STACK=1` prints the VM call stack
on a `panic`.

## Step 4 as built

State sized by an argument: delays of every kind, and with them the recurrences (filters,
phases, lags), and random draws. The effects library's `tremolo`, `vibrato`, `flanger`,
`phaser`, `chorus`, `echo`, `diffuser`, `distortion`, `lofi`, `pitchShift`, `dampcomb` and
`wah` compile over a symbolic width as they are.

- **Delay state is instance memory of the padded count**, allocated in `_allocArgs`:
  - one sample: `T* d` of one value a channel;
  - a ring of fixed length read at fixed times: one block, tap-major,
    `d[tap * padded + channel]`, so a tap's channels are one vector load;
  - a ring of fixed length with variable-time reads: `T (*d)[length]`, a ring a channel;
  - a ring of run-time length (`maxDelay`): `T** d`, a pointer a channel, the rings
    allocated in `init`. The padding lanes share one more ring, as in step 0.
- **Reads and writes** in a symbolic loop go through `_symDelayFixRead`, `_symDelayVarRead`
  and `_symDelayWrite`: a vector load or store where the delay has the loop's count, lanes
  through the channel table or a constant modulus where it is narrower. A delay of a
  fixed count read in a loop over an argument keeps its fixed storage.
- **Initial values** are written by a loop in `init`; a value narrower than the delay
  broadcasts into it as an operand does.
- **A delay written a block at a time** (a pure delay with interpolated reads) has its write
  pass as a loop over the channels.
- **Recurrences take the per-channel form.** The block forms (scan, state-space) stay with
  fixed counts of 1 to 3, as designed.
- **Random draws** needed nothing: a loop with one is serial to the count, one generator for
  the node, the same draws in the same order as the fixed def.
- **The refusal is tighter.** Every node computed in a loop over a symbolic count must be of
  a kind the general body generates, whatever its own count, and an elementwise node with a
  symbolic input must have a symbolic count itself.

A fault in fixed code turned up and is fixed: a delay's initial value narrower than the
delay (`d init(1, [0.7, -0.3] vec)` on 6 channels) was read past its end. No graph in the
corpus had one; the corpus C++ is byte-identical.

ns per sample for the whole def, general body against the same def with the size written in
(best of 3):

| channels | 1 | 2 | 4 | 5 | 8 | 12 | 13 |
|---|---|---|---|---|---|---|---|
| `lpf`, a frequency a channel, general | 2.7 | 2.9 | 3.1 | 3.5 | 3.6 | 4.9 | 6.6 |
| `lpf`, fixed | 0.4 | 0.8 | 2.6 | 2.9 | 2.6 | 3.1 | 3.3 |
| `sinosc`, general | 4.8 | 5.1 | 5.2 | 5.7 | 5.8 | 7.0 | 8.9 |
| `sinosc`, fixed | 1.2 | 4.8 | 3.6 | 4.5 | 4.5 | 6.6 | 8.5 |
| one-sample recurrence into `tanh`, general | 3.6 | 3.7 | 3.9 | 7.0 | 7.2 | 10.5 | 13.8 |
| one-sample recurrence into `tanh`, fixed | 0.9 | 1.8 | 3.6 | 6.8 | 6.9 | 10.5 | 13.9 |
| `combl` (interpolated ring), general | 11.7 | 11.5 | 4.7 | 12.7 | 8.4 | 22.6 | 39.2 |
| `combl`, fixed | 0.8 | 1.5 | 3.8 | 12.0 | 8.1 | 24.3 | 40.3 |
| `echo`, general | 2.4 | 2.7 | 2.9 | 5.7 | 7.2 | 22.2 | 41.0 |
| `echo`, fixed | 0.6 | 1.4 | 2.3 | 5.5 | 8.8 | 28.8 | 54.8 |
| 3-tap FIR (fixed ring), general | 2.0 | 2.2 | 2.3 | 3.5 | 3.6 | 5.1 | 6.4 |
| 3-tap FIR, fixed | 0.9 | 1.4 | 0.6 | 1.1 | 1.2 | 3.5 | 4.5 |
| `white`, general | 1.2 | 2.4 | 4.7 | 5.9 | 9.3 | 13.8 | 15.0 |
| `white`, fixed | 1.1 | 2.2 | 4.9 | 5.6 | 8.3 | 12.3 | 14.3 |

- **Where a sample costs real work the general body is at the fixed code's speed** from 4
  channels up (the `tanh` recurrence, `sinosc`, interpolated delays, noise), and faster for `echo`
  at 8 and more.
- **A cheap recurrence is up to 2 times slower at 12 and more channels** (`lpf`: 6.6 against
  3.3 at 13). Two causes, measured by hand on the generated code:
  - its state goes through memory every sample, where the fixed code keeps up to 16
    channels of it in registers. With the state of 16 channels at a time in locals (a
    lambda templated on the number of vectors, run a block at a time for each 16) the same
    body ran at 4.5 to 5.2;
  - the rest is the ports moved through block buffers, as for the trivial graphs of step 3.
  Not built; it is the first item of step 9.
- **At 1 and 2 channels** the padded vector costs most where the work is an interpolating
  kernel a lane (`combl`: 11.7 against 0.8). The specialised bodies for 1 and 2 (step 5)
  are for this.
- **A fixed ring read at fixed times is 1.5 to 3 times slower:** the fixed code keeps a
  short ring in locals.

Still refused for a symbolic size, with the step that takes them: reductions and the
operations along an axis (6), so `compressor`, `limiter`, `reverb` and the other effects
that sum or take a maximum over channels; control flow (8), so `lfnoise0/1/3`; voicers (7);
buffers and sample banks, whose reads have a fixed channel count of their own and are in no
step yet. `pink(n)` builds a generator a channel, so its node count depends on the size and
it cannot take an argument as written.

Tests: `synthc_dump/dims.x` has eleven more defs with state (30 general bodies in all), which
`run_dim_bodies_test.sh` compares with the fixed defs at the nine tuples;
`run_dim_args_test.sh` plays a def whose state is a held pair of values through the engine.

## Step 5 as built

**Specialised bodies.** `defSynth(fn, name, sizes)` builds the general body and, for each
tuple of `sizes`, the same graph function with those numbers in place of its arguments
(`dimFixed`): an ordinary def with every optimisation.

```
lpfN defSynth("lpfN", [[1], [2]]) await;
newNode("lpfN", 100, [2]);     -- the body built for 2
newNode("lpfN", 101, [5]);     -- the general body
```

- The plugin is `genVariantPlugin`'s: each body in its own namespace, and a wrapper that
  takes the specialised body for a node's arguments if there is one, else the general body.
- **The defaults need not be listed.** The def at its defaults is then the general body
  (`load()` and the buffer, bank and tag tables come from it).
- **Shapes come from the general body at every size**, so a port has the same axes
  whichever body runs: 1 wide is `[1]` from the body built for 1 too.
- **A tuple that breaks one of the def's conditions is an error of the definition**
  ("evenS at the sizes [3]: the sizes do not allow this: 2 divides 3").
- **A def the general body does not compile yet is still built for its listed sizes** and
  its defaults; `defSynth` says so, with the reason, and other sizes are refused when a node
  is made. So a def that uses a reduction can be given sizes today. Its 1 wide port is a
  scalar, as from `defSynthArgs`: there is no general body to give the shape.
- The bodies must have the same ports but for shape, and the same buffers, sample banks and
  voicing.

**Static plugins.** A def with arguments exports like any other
(`TZPL_STATIC_PLUGIN_OUT`): the general body alone from plain `defSynth`, or with its
specialised bodies. The static plugin table of a general-only def now carries
`loadArgDefs` (it was left out).

**Graph defs.** `graphdef.x` takes its sizes from `dims.x`: `arg` there is the same
function, and an inner node's size is a `Dim`, so arithmetic works as in a synthdef.

```
defGraph("wideG", fn() Void {
    let n = arg("chans", 2);
    ugenN("gainD", [n], [inlet("in")]) outlet("narrow");
    ugenN("pairD", [n * 2], [inlet("wide")]) outlet("pairs");
});
```

- The engine holds a size as a small expression in postfix order
  (`GraphDefDesc::ArgOp`: constant, argument, add, multiply, divide, lcm, divide rounding up), checked for
  form when the graph is defined and evaluated for each node made. The earlier constant or
  argument index (`ArgRef::isRef`, `value`) still works.
- A size that does not come to a whole number of at least 1 refuses the node
  (`n // 2` at 5), as the def's own conditions do.
- Conditions recorded while a graph def is built (`multipleOf`) are not sent to the
  engine: the inner defs check their own, and a division checks itself.

Tests: `run_dim_sizes_test.sh` (bodies for 1 and 2 beside the general body, an unlisted
default, a def with no general body, a tuple the def refuses, a render);
`run_dim_args_test.sh` has the graph defs; `static_plugins_e2e.sh` exports and links a
general-only def and one with bodies for 1 and 2, and requires the same samples as the
dylib build.

Not done here: the ugen library itself (the plan's "can start"), and the user guide. The
older `defSynthArgs` (a graph function of `[Int]`, variants only) is unchanged.

## Order of work

Each step leaves the tree working and is tested alone. A symbolic dimension reaching code that
has not been converted yet is refused at definition with a message naming the operation and
the node; it never produces wrong code. That list of refusals shrinks step by step.

| | What | Test |
|---|---|---|
| 0 | **Done.** Vector loops over channels at any count: multiples of 4 directly, others rounded up, padded lanes, padded port pointer tables. Fixed defs only. | `forms_equiv` against the serial form; the timing table above at 3, 5, 11, 12, 13, 20 |
| 1 | **Done.** `Dim` in the front end: the type, its arithmetic and canonical form, conditions, `arg`, `Shape` of `Dim`s, `Int | Dim` in the libraries. Numbers only reach synthc. | Unit tests of the algebra in `lang/tests`; the corpus C++ byte-identical |
| 2 | **Done.** `Dim` through synthc: `ctx.shape` and `ctx.chans` symbolic, every shape rule in the table above, the conditions, the refusal of unconverted code. No general body yet. | The analysis dump shows symbolic shapes and conditions for a new corpus file; corpus C++ byte-identical |
| 3 | **Done.** General body, elementwise: storage in `allocArgs`, the loop of step 0 with `cp`, broadcasts, `shapes` with conditions. Any number of arguments, on any axes. | General body against the same sizes compiled in (`forms_equiv`), at 1, 2, 3, 4, 5, 8, 12 and at pairs of sizes; a render test |
| 4 | **Done.** State: recurrences, delays, random sources, parameter groups | Filters, oscillators, combs; the timing table, general against fixed |
| 5 | **Done.** `defSynth` builds it; specialised bodies; static plugin export; a graph def passing arguments through | `static_plugins_e2e`; the ugen library can start |
| 6 | **Done** (but `stride`). Along an axis: `reduce`, `scan`, `at`, `put`, then `take` / `drop` / `slice` / `stride` / `stutter` / `rotate` / `reverse` / `permute` / `reshape` / `join` | The corpus's shape-operation graphs, rewritten with an argument |
| 7 | **Done.** The voice count as an ordinary `Dim`; voices by channels; step 3's stand-in runs removed | `run_dyn_voices_test.sh`; a voices corpus against fixed builds |
| 8 | **Done.** Control flow (`if_`, `switch`, `for_`, `pause`) and `spectralChain` over symbolic widths | Their corpus graphs with an argument |
| 9 | Follow-on performance of the general body (see "Step 9: performance to revisit") | The timing tables of steps 3 and 4, general against fixed |

By a grep, about 300 lines in synthc read a channel count or a dimension as a number, 217 of
them in `codegen.x`. Step 2 turns each into either a symbolic use or a guarded request for the number,
which is where the refusals come from. That step is the bulk of the mechanical work; steps 3,
4 and 6 are where the code generation is new.

## Step 6 as built

Reductions and the operations along an axis over sizes that depend on an argument: `sum`
and the other reductions (whole, or along an axis), `scan`, `at`, `put`, `take`, `drop`,
`slice` (fixed or signal offset), `stutter`, `ncyc`, `rotate`, `reverse`, `transpose` /
`permute`, `reshape`, `join` and `stack`. With them go the effects that fold over channels:
`compressor`, `limiter`, `expander`, `noiseGate`, `booster`, `swell`, `envfollow`,
`autowah`, `reverb`, `formant`.

- **The index arithmetic is the fixed code's with the sizes read from the instance**
  (`_genVecSym`, `_symSplit`, `_symJoin`): an element of the result splits into outer
  block, index along the axis and inner offset, the operation maps the index, and the
  three join again with the input's axis length. A size that is a number stays a literal.
- **The element is then read from the input in the input's own shape** (`_symElem`),
  whether the input is stored or is itself a view or an inlined expression, so views
  compose with no copy as they do in fixed code.
- **A reduction or a scan is a loop in place** over its elements (`_symFold`), a run-time
  count and stride apart.
- **`put`, `join` and `stack` build their output in a block** as in fixed code, with
  run-time counts, slabs and offsets (`_genVecPutSym`, `_genVecJoinSym`).
- **A result may be a fixed count from symbolic inputs** (`sum`, `take(2)`, `at`): its loop
  is an ordinary one, and only the reads of the symbolic input go through the forms above.
- **Loops with one of these run one element at a time**, as most do in fixed code;
  `reshape` keeps a vector loop, since it reads the same elements in the same order.

**`stack` broadcasts its inputs against each other**, by the least common multiple of each
dimension, as an elementwise operation does, for fixed sizes as well as symbolic ones. It
used to need signals of one shape, with a one-channel signal broadcasting. With two
arguments that rule could not be kept the same for a def and for that def with numbers
written in: the symbolic rule recorded "equal", so the general body refused a 1 wide
input that the fixed def took. The lcm rule has no condition and includes the old cases;
shapes that were an error (a matrix against one of its rows, 2 against 3) now broadcast.

**`stride` along an axis of symbolic length was still refused** (until 2026-12-20: `ceilDiv`), in the analysis. Its
length is the quotient rounded up, which is not a polynomial of the arguments, and
recording "k divides n" would refuse sizes the fixed def takes. It needs an atom of its
own, as `lcm` has. A def that uses it can be given listed sizes (step 5).

Two faults in fixed code turned up and are fixed (neither in the corpus, whose C++ is
byte-identical):

- `put` on a one-channel signal named an undeclared array and did not compile;
- in a `stack`, an input after a one-channel input was written one channel too far.

`defSynth(fn, name, sizes)` now also builds a def for its listed sizes when the general
body is refused in the analysis (as `stride` is), not only in the code generator.

ns per sample for the whole def, general body against the same def with the size written in
(best of 3; `8,8` is an 8 by 8 matrix):

| sizes                                       | 2    | 4    | 8    | 13   | 8,8  |
| ------------------------------------------- | ---- | ---- | ---- | ---- | ---- |
| `sum`, general                              | 0.5  | 0.9  | 1.8  | 1.9  |      |
| `sum`, fixed                                | 0.7  | 1.2  | 2.3  | 3.7  |      |
| `in * gain` summed, general                 | 1.6  | 2.1  | 3.2  | 4.0  |      |
| `in * gain` summed, fixed                   | 0.1  | 0.6  | 1.1  | 1.8  |      |
| matrix by a row, summed along rows, general | 3.4  | 5.2  | 9.2  | 14.5 | 27.0 |
| matrix by a row, summed along rows, fixed   | 0.7  | 1.2  | 2.4  | 6.0  | 11.9 |
| column sums of a matrix, general            | 1.5  | 2.1  | 4.7  | 8.5  | 18.7 |
| column sums of a matrix, fixed              | 1.2  | 2.4  | 5.4  | 8.9  | 17.8 |
| `reverse`, general                          | 0.9  | 1.0  | 1.5  | 2.3  |      |
| `reverse`, fixed                            | 0.7  | 1.4  | 2.7  | 4.4  |      |
| `scan`, general                             | 1.7  | 3.8  | 8.5  | 16.8 |      |
| `scan`, fixed                               | 0.8  | 1.4  | 3.0  | 5.6  |      |
| `join` of two, general                      | 3.9  | 5.2  | 7.4  | 11.2 |      |
| `join` of two, fixed                        | 1.2  | 2.4  | 5.0  | 7.9  |      |
| `transpose`, general                        | 2.7  | 5.1  | 9.9  | 16.2 | 40.3 |
| `transpose`, fixed                          | 1.4  | 2.8  | 5.6  | 9.0  | 29.0 |
| `compressor`, general                       | 5.1  | 5.4  | 6.7  | 10.0 |      |
| `compressor`, fixed                         | 3.7  | 4.0  | 5.1  | 6.5  |      |
| `reverb`, general                           | 23.7 | 23.7 | 25.2 | 29.7 |      |
| `reverb`, fixed                             | 22.5 | 23.0 | 24.5 | 28.8 |      |

- **At or ahead of fixed code:** plain reductions, column sums, `reverse`, `at`, and
  anything where the operation is a small part of the work (`reverb`).
- **1.5 to 4 times slower:** a reduction of a computed product, a matrix mixed down,
  `scan`, `join`, `transpose`. The fixed code has the counts as constants, so the compiler
  unrolls and vectorises the folds and copies; here they are loops of run-time length,
  and the ports move through block buffers. Both are in step 9.

Tests: `scripts/dim_axes_corpus.x`, 224 defs: every operation along every axis of a row,
a matrix and two rank-3 shapes made of two arguments, with views read by reductions and by
other views; `run_dim_bodies_test.sh` compares each with the fixed def at four size pairs,
lengths of 1 included. `synthc_dump/dims.x` now has 47 general bodies. The shape
operations test has `stack` cases for the broadcast and for a one-channel input first.

## Step 7 as built

The voice count is an argument like any other, and so is a voice's channel count.

```
fn poly() S {
    let c = arg("chans", 2);
    voicer(arg("voices", 8), fn() S {
        sinosc(noteParam("freq", fspec()) * control("ratio", lspec(0.5, 2.0, 1.0), c)) * gate()
    }) sum(0) outlet
}
poly defSynth("poly") await;
newNode("poly", 100, ["voices": 32, "chans": 5]);
```

- **`voicer` takes a `Dim`.** The IR's voicer node carries it, the `notes` input is
  `voices` rows, and the voicer's output is `voices` by the voice's channels: a signal of
  a symbolic size like any other. `defSynthVoices` and the static plugin export, which
  open the count of a graph that writes it as a number, now do so by making the number
  the default of an argument `voices` at import (`scVoicesOpen`). One analysis, one code
  generation: the two stand-in compiles and their comparison are gone.
- **What a graph does with the voicer's output is the general body's.** Before, only a
  sum over the voices left the count open. Now anything the general body compiles does:
  a level or a pan position per voice, a filter after the voicer on `voices` channels,
  `max`, `reverse`, `at`, a reshape. A graph that puts a condition on the count (the
  voices reshaped into pairs: an even count) is built, and a node whose count breaks the
  condition is refused by `shapes`, where such a graph used to be refused whole.
- **The voice code for a run-time count is step 3's (of the earlier plan), unchanged:**
  the instance fields `nv` and `nvp` wherever the count went, per-voice arrays allocated
  in `allocArgs`, four voices at a time with the voices padded to 4. It now sits inside
  the general body: one `allocArgs`, one `shapes`, one argument table.
- **The stand-in survives as a constant in the code generator, not as a compile.** Where
  a voice count picks the *form* of the code (flat voices in groups of four; whether a
  loop is one vector), a symbolic count answers as 20 does: a multiple of 4 above 8 that
  is not a power of two, which selects the general form. The number must never be
  written. The run-time voices test generates the voiced corpus at stand-ins 20 and 28
  (`SYNTHC_VOICE_STANDIN`) and requires the same text.
- **Voices by channels.** A voice whose channel count depends on an argument runs in the
  per-voice-struct layout, its loops the general ones over that count:
  - Its state (recurrence and delay state, parameter values held per voice) is memory of
    the padded count per voice: pointer members of `VoiceState`, allocated for every
    voice in `allocArgs`. Clearing a voice's state keeps the pointers and clears what
    they point at.
  - Delay lines of a run-time length are a ring per channel per voice, the padding lanes
    sharing one more, as in the root graph.
  - The voicer's output is `[voice * chans + channel]`, unpadded, so the root graph reads
    it as `voices` by `chans`. A vector of the voice's result stores only the lanes that
    are channels of that voice.
  - The live flags and peaks that idle voices use are `voices * chans` scratch.
  - A voice count written as a number with a symbolic channel count is the same code
    with the number in the voice loops.
- **Refused:** control flow in a voice whose channel count is symbolic (lifted in step
  8), and a note parameter with a symbolic number of columns (the front end needs the number).
- **Three faults in fixed code** turned up against the new corpus and are fixed:
  - A voice of 3, 5, 6 or 7 channels (a count padded to whole vectors) stored whole
    vectors into its slot of the voicer's output: into the next voice's slot and its
    peaks, and one to three elements past the array after the last voice.
  - The same voices with a delay line of run-time length had no ring for the padding
    lanes, and read and wrote through a null pointer (a crash at the first sample).
  - `at` on a one-channel signal generated C++ that did not compile.
- **Speed** against the same def with the sizes written in. Time per sample for the whole
  def, ns, general / fixed, best of 3, every voice running (`silence` 0):

  | voices, chans | 4, 2 | 8, 2 | 16, 2 | 13, 3 | 32, 4 |
  |---|---|---|---|---|---|
  | sine voice, mono, summed | 5.0 / 4.6 | 6.2 / 5.4 | 10.6 / 9.1 | 10.1 / 23.8 | 19.6 / 17.8 |
  | saw and lowpass voice, mono | 4.9 / 4.3 | 6.1 / 4.9 | 8.7 / 7.1 | 8.5 / 16.1 | 14.8 / 12.8 |
  | sine voice, a level per voice | 5.6 / 4.7 | 7.4 / 5.5 | 13.0 / 9.9 | 12.2 / 25.6 | 24.3 / 19.7 |
  | sine voice of `chans` channels | 17.8 / 5.6 | 32.9 / 9.5 | 66.2 / 18.8 | 60.5 / 42.1 | 164.0 / 70.4 |
  | saw and lowpass of `chans` channels | 22.0 / 4.4 | 37.5 / 7.3 | 71.7 / 13.1 | 102.1 / 92.1 | 280.1 / 55.0 |

  - The voice count alone costs 1.1 to 1.3 times the fixed def (the earlier plan's step 3
    measured the same), and at 13 voices the general body is ahead, since the fixed def
    runs 13 voices a voice at a time and the general one four at a time.
  - Voices by channels is 2 to 5 times slower than the fixed def where the fixed def
    lays its voices out flat (2 or 4 channels: one vector loop over voices x channels),
    and about level with it where the fixed def uses per-voice structs too (3 channels).
    The general body always runs a voice at a time here, a vector loop over a padded
    2 channels, with state behind a pointer per voice. See step 9.
- **The fixed corpus's generated C++ is byte-identical** to step 6's.
- **Tests:**
  - `integration-tests/scripts/dim_voices_corpus.x`, 33 voiced defs with the voice
    count, the channel count or both as arguments, each compared with the same def with
    the numbers written in at six size pairs (`run_dim_bodies_test.sh`).
  - `run_dyn_voices_test.sh`: the 40 voiced corpus synths that take a run-time count
    against the count compiled in, as before; the stand-in check above; a def with a
    condition on its count; a def with both arguments through plain `defSynth`.

## Step 8 as built

Control flow and `spectralChain` over sizes that depend on an argument, in the root graph
and in a voice.

- **Control flow needed no new code generation.** An `if_`, `switch` or `for_` node is a
  block around its branches' own loops, and those loops were already the general ones.
  What the earlier steps built carries it: a branch's result is scratch memory of the
  instance, state inside a branch (recurrences, delay lines, random draws) is instance
  memory, and in a voice both are the voice's. The step lifted the refusal and added the
  corpus. `pause` and `pull` are `if_`.
  - So `lfnoise0`, `lfnoise1` and `lfnoise3` take an argument for their channel count
    (delay writes and random draws in a branch taken when any channel's phase wraps).
  - A `for_` count is still a number, not a size.
- **`spectralChain` over a symbolic channel count.**
  - The two rings, the FFT buffer and the frame are each one run of `chans * fftSize` in
    the instance (channel `c` at `c * fftSize`), allocated in `allocArgs`; `init` clears
    the rings. The fixed form keeps a ring per channel behind a pointer array.
  - The per-channel work (ring write and read, windowing, the transforms, overlap-add)
    is loops to the count.
  - The frame is a signal of `[chans, 2, fftSize / 2]`, a symbolic size, so the body's
    loops are the general ones and `specRe`, `specMag`, `specPolar` and the rest are the
    axis operations of step 6.
- **Three faults in fixed code** turned up against the new corpus and are fixed:
  - **`spectralChain` inside a voicer kept one chain's state for all voices:** every
    voice wrote the same rings and advanced the same positions, so the result was wrong
    with more than one voice running. Each voice now has its own rings and positions
    (members of `VoiceState`; the FFT setup, window, FFT buffer and frame stay shared),
    and a new note starts with empty rings. `run_dim_bodies_test.sh` compares a chain in
    each voice with one chain over the voicer's output, which fails if state is shared.
  - `for_` in a voice laid out as per-voice structs did not compile as C++ (the note
    reset treated the count, which has no channels, as an array).
  - A branch or loop body in the root graph that reads the voicer's output did not
    compile as C++ when the voices are flat (the output, kept in the instance for the
    branch, was referred to without an index).
- **Speed** against the same def with the sizes written in. Time per sample for the whole
  def, ns, general / fixed, best of 3:

  | chans | 1 | 2 | 4 | 8 | 13 |
  |---|---|---|---|---|---|
  | `if_` between two gains | 6.1 / 1.4 | 6.1 / 2.5 | 6.3 / 2.7 | 7.3 / 3.0 | 9.1 / 4.0 |
  | `if_`, a lowpass in one branch | 8.4 / 2.9 | 8.5 / 4.9 | 9.2 / 6.2 | 13.0 / 10.6 | 21.0 / 19.4 |
  | `switch` of three | 6.5 / 2.4 | 7.0 / 3.5 | 6.9 / 3.3 | 8.4 / 4.5 | 11.4 / 7.0 |
  | `pause` of a sine | 4.3 / 2.5 | 4.5 / 4.1 | 4.6 / 4.2 | 5.9 / 6.3 | 9.4 / 10.7 |
  | `lfnoise0` | 2.3 / 1.2 | 3.0 / 2.2 | 6.1 / 2.6 | 9.7 / 3.5 | 13.7 / 5.4 |
  | `lfnoise1` | 2.4 / 1.3 | 2.9 / 2.2 | 6.2 / 2.6 | 9.4 / 4.8 | 14.4 / 5.5 |
  | spectral gain, 256 / 64 | 12.4 / 8.2 | 18.3 / 14.9 | 30.6 / 27.1 | 54.6 / 54.1 | 85.1 / 85.4 |
  | spectral polar, 256 / 64 | 23.9 / 18.9 | 42.3 / 38.8 | 81.4 / 76.5 | 157.3 / 153.1 | 256.4 / 255.2 |
  | `if_` in a voice of `chans`, 8 voices | 16.1 / 13.0 | 22.4 / 14.5 | 31.0 / 16.6 | 51.6 / 20.2 | 75.3 / 27.3 |

  - **Spectral chains** are level with fixed code from 4 channels; below that the 3 to 4
    ns is the ports through block buffers.
  - **Control flow** costs 3 to 5 ns over fixed code whatever the count, and less where
    the branch does real work (the lowpass, `pause`). It is the ports through block
    buffers and the branch results through scratch memory; see step 9.
  - **`lfnoise0/1`** are 2.5 times slower at 8 and more channels: the phase and held
    values are one-sample state through memory (step 9's first item), in a branch too.
  - **In a voice of `chans` channels** the gap is step 7's voices by channels.
- **Tests:** `integration-tests/scripts/dim_flow_corpus.x`, 50 defs: `if_` (nested, two
  in one graph, with state in a branch, over a matrix, with branches of different
  widths, over a voicer's output), `switch`, `for_`, `pause`, `pull`, the `lfnoise`
  family, the same inside voices with the voice count a number or an argument, and
  spectral chains (identity, gains, polar, bin masks, a branch in the body, over a
  voicer's output, inside a voice). The tests and gates in it change several times in
  the fifth of a second the comparison runs. `run_dim_bodies_test.sh` compares each
  with the same def with the numbers written in at six size pairs, lengths of 1
  included.

## The ugen library (not a step of this order)

The library of precompiled ugens (math operators, `common_ugens.x`, `filters.x`, the
`effects.x` ugen layer) is milestone 4 of `devplans/SUBGRAPH_PLAN.md`, not started. With
this work each ugen can be one def with a `chans` argument, bodies for 1 and 2, and the
general body, in place of that plan's fixed width variants.

The surface wanted for a graph def is a synthdef's: `in combn(delayTime, decayTime)`, the
widths inferred from the inputs, with `ugenN(def, sizes, args)` as the low-level form the
wrappers call. That needs, in `graphdef.x`:

- a signal type that carries its shape (a `G` is a node and a port index today), so each
  generated wrapper sizes its node from its inputs: the lcm of their shapes, a `Dim`,
  passed as the inner node's argument (the size expressions of step 5);
- the output shape of each ugen by rule from the manifest;
- the operators mapped to the math-operator defs the same way.

What does not fit a compiled def directly: ugens that read buffers or sample banks (not
compiled for a symbolic size), ugens whose node count depends
on a size (`pink(n)` as written; to be rewritten over a matrix), and compile-time arguments (an interpolation kind, a
maximum delay time), which become a def per choice or init-time inputs.

Suggested place: after step 6, since reductions unblock a large share of the library; it
can start earlier on what compiles now. Not decided.

## Step 9: performance to revisit

Not scheduled; collected here from the measurements of steps 3 and 4 so they are not lost.
Each is a change to how a region of the general body is generated, not to what it computes.

- **State of N channels in locals within a loop.** A cheap recurrence (`lpf`) is up to 2
  times slower than fixed code at 12 and more channels, because one-sample state goes
  through memory every sample; the fixed code holds up to 16 channels of it in registers.
  The remedy tried by hand: the region's body as a lambda templated on a number of vectors
  `NV` (1 to 4), taking a first channel `g`. It loads the state of channels
  `[g, g + 4 * NV)` into local arrays `l_d<k>[NV]`, runs the whole block with the channel
  loop as `for (i = g; i < g + 4 * NV; i += 4)` and state read as `l_d<k>[(i - g) >> 2]`,
  and stores the state back. The caller runs `NV = 4` for each 16 channels and one call of
  `NV` 1 to 3 for the rest. `NV` is a constant in each instance, so the arrays become
  registers, and the recurrences of the 4 vectors overlap as they do in fixed code.
  Measured on `lpf` at 13 channels: 6.6 ns to between 4.5 and 5.2 (fixed: 3.3).
  - It applies to a region whose loops all run over the same symbolic count, as vectors,
    and whose delays are one-sample delays of that count. A ring in the region needs a
    local copy of its write position for each call, added once after the calls.
  - Not the simpler interchange (one vector of channels at a time over the block): that
    puts state in registers but runs the vectors' recurrences one after another, which
    the voice-group form's cost table already shows losing for short recurrences.
  - Step 7 has the same shape of problem: per-voice state sized by a run-time count.
- **Ports without block buffers.** The rest of the `lpf` gap, and the 2 to 3 times of a
  graph with almost no work (step 3), is ports moved through row buffers of the whole
  block. Fixed code transposes 4 samples at a time into rows on the stack
  (`portToRows4`), or reads ports in place. The general body could do the same with a
  pointer table of the padded count in the instance (the real channels from the port, the
  rest at a zero or scratch block, as step 0 does for fixed padded counts).
- **A short ring of fixed length in locals.** A 3-tap FIR is 1.5 to 4 times slower: fixed
  code copies a ring of up to 8 samples and 16 channels into locals for the block.
- **Reductions and copies of run-time length.** A reduction of a computed product, a
  matrix mixed down, `scan`, `join` and `transpose` are 1.5 to 4 times slower than fixed
  code (step 6's table), which has the counts as constants and so unrolls and vectorises
  them. Candidates: vector folds over a stored input (4 at a time with a tail), `scan` as
  a running fold along the axis in place of a fold per element, block copies for `join`
  and for views that are contiguous runs.
- **Lanes of padding that cost a kernel.** At 1 and 2 channels an interpolated delay read
  pays for 4 lanes. The specialised bodies of step 5 cover 1 and 2; 3, 5, 6 and 7 still
  pay for one to three lanes they do not use.
- **Voices by channels, flat.** A voice whose channel count is symbolic runs in per-voice
  structs, 2 to 5 times slower than the fixed def's flat layout at 2 or 4 channels (step
  7's table). The flat layout splits its index with a shift and a mask, so it needs a
  power of two. Candidates: one loop over `voices * chans` with the voice index kept
  beside the channel index (no division), per-voice state in one block per member
  instead of a pointer per voice, or vectors across four voices of one channel.
- **Control flow and spectral chains.** A branch's result goes through scratch memory
  and the ports through block buffers (3 to 5 ns a sample on a def that does little
  else). A spectral body's loops over the frame are serial, with a division in the
  index of the axis operations (`specMag` and the like); fixed code has the same serial
  loops with constant strides. Both could run as vectors over the frame.
- **Size fields in a voiced def's `process`** are read through `p` (the voice arrays are
  passed as parameters to avoid reloads after vector stores; the `nd` fields are not yet).

## Engine and ABI

No ABI change is expected: `loadArgDefs`, `shapes` and `alloc` with arguments carry all of it.

One addition on the graph def side, made in step 5: an inner node's argument was a number or
one of the graph def's arguments. It is now any expression of them (an inner node of `2 * n`
channels), which the engine holds in postfix order and evaluates for each node made.

## Decisions

1. **Broadcasting:** lcm for every dimension, fixed or symbolic (first decided as
   sub-multiple for symbolic ones, then changed; see Broadcasting).
2. **Where `arg` lives:** `arg(name, default)` inside the graph function with plain
   `defSynth`, matching `graphdef.x`. The specialised tuples are an optional argument to
   `defSynth`.
3. **Mixed lists:** a list of dimensions is a `[Dim]` and a number in it is coerced with
   `asDim`: `[n // 2, 2 asDim]`.
4. **Errors at instantiation are acceptable** where a relation between dimensions cannot be
   decided at definition.

## Not verified

- The cost of run-time strides against literals in the operations along an axis (step 6
  measures; step 3 measured the run-time loop bound, see above).
- That random sources give channel c the same stream at every size, which comparing the
  general body with a fixed one needs.
- That the canonical form decides every equality the shape rules ask for once `lcm` atoms and
  differences are in play. The error is one-sided. "Same" is always right. "Different" can be
  wrong, when two forms are equal at every instantiation the conditions allow but not as
  polynomials (`lcm(n, 2)` and `n` when `n` is always even and that was not declared). So a rule that
  needs two sizes equal and cannot show it records the equality as a condition and does not
  refuse. Nothing valid is refused and no wrong code is produced; the cost is that a def which
  can never be instantiated, or only at some sizes, is found at `newNode`, not at definition.
