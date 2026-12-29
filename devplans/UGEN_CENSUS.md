# Ugen census: what compiles with a channel count that is an argument

First run on 2026-12-19, on `b2d851e`. This is the run of 2026-12-20, after the faults it found were
fixed, for milestone 4 of `SUBGRAPH_PLAN.md` (the precompiled ugen library). It replaces the estimates in `DYNAMIC_OPEN_ITEMS.md`, which came from reading and a
grep.

To run it again (about 6 minutes on 16 cores; needs `tzpl_app` and `forms_equiv` built):

    python3 integration-tests/ugen_census/run.py /tmp/census
    python3 integration-tests/ugen_census/run.py /tmp/census --gain 8 'comb/5 cubic' exprand/4

## Method

- **What.** 572 entries: every public signal function of `common_ugens.x`, `filters.x` and
  `effects.x` (each overload and each interpolation kind counted separately), the operators of
  `synthdef.x`, and hand-written defs for delays, buffers, axis operations, control flow and
  random sources. Not covered: the `fx*` whole defs, `instruments.x`, `complex_signal.x`.
- **How.** Up to three defs each, 1079 in all: the ugen's parameters as controls of `chans`
  channels ("per channel"), as one-channel controls ("shared"), or as audio inputs.
- **Check.** Each def is built with `chans` an argument and with the number written in, at 5 and
  at 2 channels, and the samples are compared. Buffers and sample banks are given content. (They
  were empty in the first run, so its buffer entries compared silence.)
- **What it cannot see.** A fault that both builds share. `run_channels_test.sh` covers that for
  what was fixed: each function of n channels against n copies of one channel.
- **Limits.** Two sizes, a fifth of a second, one set of input values. Speed was not measured.

## Result

| | Entries | All ways | Not |
|---|---|---|---|
| `common_ugens` | 359 | 354 | 5 |
| `filters` | 20 | 20 | |
| `effects` | 33 | 33 | |
| operators | 88 | 87 | 1 |
| buffers, banks | 30 | 30 | |
| delays | 6 | 6 | |
| axis operations | 22 | 22 | |
| control flow | 8 | 8 | |
| random, shared input | 6 | 6 | |
| **Total** | **572** | **566** | **6** |

- The 6 are not faults: `panfuns` returns a list for a one-signal argument; `!` takes an
  integer; `seq` and `iseq` were given a fractional length (both pass with a fixed pattern and an
  integer length); `init` and `mouseButton` have no width.
- 561 entries passed with an audible output, at gain 1 or 8. 5 were silent at both, so they show
  only that the code compiles: `==`, `burst` (3 arguments), `isint`, `nochange`, `sharedIn`.
- The only condition any def put on `chans` is `drop(1)`: at least 2.
- `pink` at 2 channels is the same noise with other random numbers: it draws twice a sample, and
  a vector loop takes the draws in another order. `run_pink_test.sh` checks its spectrum.

## Faults found, all fixed

In the compiler:

1. **Buffer and sample bank reads** were refused with the count an argument (23 entries: `osc`
   at a frequency that is a signal, `vread`, `read`, `lookup`, `loopPhasor`). Looking into it
   showed a fault in fixed code too: a read had the width given by its `chans`, whatever its
   index, so `osc` at 3 frequencies played the first only. A read is now elementwise over its
   index, and a bank lookup over its pitch and velocity.
2. **A delay time or an initial value per channel** stopped the compiler in `comb` and `alpas`
   with cubic, lagrange or sinc, `combn`, `alpasn` and `z1(a, i)`. In fixed code, what was
   computed from an input when a node is made saw 0: `combn` made a line of 128 samples whatever
   its delay time. An input now reads as its initial value there. A line whose maximum
   depends on inputs was first sized from their ranges; that was removed
   (2026-12-21): the maximum must be a constant or init rate, or the def is refused.
3. **A cast the compiler inserts had no shape** (`_appendCastNode`): a port of the wrong width
   and a crash in `fadeout` with shared times, in fixed code too.
4. **Padding lanes drew random numbers** (`exprand`).
5. **`stride`** along a symbolic length was refused. Its length is now an atom, `ceilDiv`.
6. **`pink`** made a generator a channel. It is now one, with a row of 16 dice a channel; a row
   of stores into a delayed signal is done in place. It costs what it did: 18 ns a sample at 8
   channels, 37 to 39 at 16.
7. **`i64` of an `f32` signal** did not compile as C++ in loops of 4 lanes.

In the library: `isuni`, `isbi`, `zapgremlins`, `trDiv`, `pan` with a constant position, the
functions that called `sgn` or `arcsin`, the operators without code, and a buffer write used as
a signal.

Found on the way:

- A value computed from a sample bank lookup outside a voicer stayed what it was when the node
  was made, with no bank loaded.
- The channel wrap of a buffer read used a mask, wrong for 3 channels.
- A value computed at init outside a voicer could not be used in a voice body that keeps its
  voices as structs.
- `defSynth` with listed sizes crashed when a port's size was an lcm.

## What it says about the library

- The wrapper for most ugens can be generated from the signature, as the census does.
- No compiler work is left that the library needs. What is left for buffers is in the engine: a
  graph def has to expose its inner nodes' buffers by name.
- Every entry that should compile does, so the manifest can be written from the census.
