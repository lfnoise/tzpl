# TZPL News

Curated highlights of what has changed, newest first. The full history is
in [git](https://github.com/lfnoise/tzpl/commits/main); this file records
the changes worth knowing about as a user of the platform. Rendered on the
documentation site as the Changelog page.

## v0.4.0 (29 December 2026)

### Added

- Graph defs: `defGraph(name, fn)` (`import graphdef.*;`) patches defs that
  are already registered into a graph that plays as one node. No compiler
  is involved, so a platform without one can still build patches, from
  the ugen library below. `ugen(def, args)` adds a node and feeds its
  inputs by position or name; `inlet`, `control` and `outlet` declare the
  graph's own ports; `node`, `input` and `out` allow loops. Inside the
  engine a graph def is a subgraph node: its inner nodes are sorted when
  it is defined and read each other's buffers directly, and to the rest of
  the graph it is an ordinary node (edits mid-block, crossfades, `setInput`
  by inlet name, feedback). An inlet named `notes` feeding a voiced def
  makes the graph def voiced.
- Static plugins, for platforms with no compiler: defs can be linked into
  the app instead of loaded as dylibs. Running a script that defines defs
  with `TZPL_STATIC_PLUGIN_OUT=<dir>` writes their C++, and building with
  `-DTZPL_STATIC_PLUGINS_DIR=<dir>` links them in and registers them on
  every engine. With `-DTZPL_NO_COMPILER=ON` (or `TZPL_NO_COMPILER=1` in
  the environment), `defSynth` uses a def that is already registered by
  that name, and otherwise fails with an error that points to `defGraph`.
- Instantiation arguments: a def can be sized when a node is made, with
  `newNode(def, id, args)` or `play(def, [4])` / `play(def, ["chans": 4])`.
  In a synthdef, `arg("chans", 2)` gives a size that depends on the
  argument; it can be used wherever a channel count or shape goes, and
  sizes computed from it (`n * 2`, `n // 2`) are exact. One plugin then
  serves every size. `defSynth(fn, name, sizes)` also builds specialised
  code for the listed sizes, and graph defs take arguments (`arg`, and
  inner node sizes computed from them). The app's graph view shows a node's
  own port shapes and arguments.
- The voice count of a voiced def can be chosen per node: `newNode(def, id,
  [voices])` runs up to the count the plugin was built for, and a def built
  with `defSynthVoices` takes any count (measured at 1.04 to 1.36 times the
  cost of a fixed count with every voice playing).
- `music.play`: `play(..., quant)` starts, and `replace(p, events, quant)`
  switches, on the next beat of a `quant`-beat grid (0: now), releasing
  the old sequence's notes there. An endless stream can be swapped on the
  beat or the bar.
- `setInput` takes a map of inputs: `node setInput(['cutoff: 900.0, 'res:
  0.5])`, with optional ramp time and curve, Symbol or String keys. A live
  proxy's `p <- [...]` now sends all its values in one bundle this way, and
  takes Symbol keys (`p <- ['freq: 130.0]`).
- `trigger`, `toggle`, `choice`, `noteParam`, the random generators
  (`frand`, `irand`, `exprand`, `coin`), the noise colours, `velvet`, the
  `dust` family and `lfnoise0`/`1`/`3` take a shape in place of a channel
  count, as `control` already did.
- A qualified enum pattern takes one pattern per field: `Shape.rect(w, h)`
  matches a two-field case, as the bare `rect(w, h)` already did; before, it
  was a parse error ("Expected ')', got ','"). In both forms a trailing
  `...` skips the remaining fields and `...rest` binds them as a tuple
  (`solid(w, ...rest)`); the bare form refused a rest before. A single
  pattern still binds all the fields as one tuple (`Shape.rect(dims)`). A
  pattern count that does not match the case is a type error naming the
  case.
- live pattern players are quantized: `play(proxy, events, ..., quant)`
  starts, and `pl replace(events, quant)` switches, on the next beat of a
  `quant`-beat grid, where the old sequence's notes are released. Left
  out, `quant` is the silo's `quant()` setting. Before, `replace` took
  effect when the old sequence's next note was due and started its first
  note late, off the grid (#22).

- Init-only note parameters: `initNoteParam(name, spec, shape)` in a voice
  body is read once, when the voice starts a note, and is fixed for that
  note; what the voice computes from it alone runs once per note. noteOn
  gives its value, and a bundle whose `noteSetParams` changes it on a
  sounding note is refused (`errInitOnlyInput`). Voiced plugins now
  describe their note parameters (the optional plugin symbol
  `loadNoteParamDefs`: names, columns, specs, which are init-only), and
  `defNoteParams(def)` reports them, for graph defs around a voiced def
  too.
- Live proxies: patterns play into a proxy given a voiced def by name (the
  library's instruments, `u_wtLead` and the others), its note parameters
  read from the def. An init-only input takes the proxy's stored value when
  the source node is made, and `set` (or `<-` with a map) that changes one
  while the source plays crossfades to a new node made with the new value.
- OSC `/engine/newNode` and NATS `engine.newNode` take instantiation
  arguments and initial input values after the node ID:
  `/engine/newNode "echo" 100 "maxDelayTime" 4.0`, `'passN 101 3 2'`.
- Signal operators that were declared but did not compile now do: `sign`,
  `//`, `clo`, `cto`, `bitCeil`, `bitFloor`, `hasSingleBit`, `lgamma` and
  `tgamma`, and `erf` and `erfc` in vector loops. New for signals: `gcd`,
  `lcm`, `bend`, `cmp`, `rotl` and `rotr`. A rotation takes the number of
  places (`a rotl(b)`); the one-argument `rotr` and `rtol`, which never
  compiled, are gone.
- The channel count of a buffer or sample bank read, of `pink` and of
  `stride` may be an instantiation argument (`arg`), and so may the sizes
  given to `fill` and `reshape`.
- A sample bank lookup with several channels of pitch or velocity makes a
  lookup for each.
- A sample bank lookup's pitch and velocity may be computed from note
  parameters, controls and values known at init, as `pitch + [0, 12]` for
  the note and the octave above. Only those, unchanged, were accepted.
- A number is a shape (`AsShape`): a count of channels. The overloads that
  took `chans Int` beside an `AsShape` are gone; calls are unchanged.
  An argument that is an `AsShape` is named `shape` everywhere (it was
  `chans`, `sh` or `a`); `chans` is left to mean a shape's channel count.
- `atMost(input, rate, what)` refuses a def whose input changes faster than
  the rate given.
- A synth reports an output as constant for the block when it is computed,
  with no state, from inputs that are themselves constant this block (or from
  values fixed at init). The engine passes that on, so a node fed by it
  computes what depends only on that input once, not every sample: a
  resonant lowpass whose frequency comes from another node's `control * 1.5`
  costs about a fifth of what it did (benchmark `ctlpair`).
- The ugen library, first part (`lang/modules/ugenlib`): the f32 unary and
  binary operators and the filters of `filters.x` as precompiled defs, so a
  graph def can patch them where there is no compiler. Each is `u_<name>`
  (`u_rlpf`, `u_mul`), with a `chans` argument (default 1; bodies made for 1
  and 2 channels, the general body for others) and its parameters as
  controls.
- Graph defs have buffers and sample banks: `buffer("wave")` and
  `sampleBank("kit")` in a graph def, bound to a node's own with `bind`
  (several nodes can share one). Loading or filling buffer k of the graph
  def's node goes into each node bound to it. graphugens has `osc(b, fm,
  pm)` and `vread(b, index, interp)` on them, and a whole sample player
  (`u_smpPerc` and the others) plays inside a voiced graph def through the
  graph def's bank.
- The ugen library is in every build: its generated C++ is checked in
  (`app/ugenlib`) and linked into the apps (`TZPL_BUILD_UGENLIB`, on by
  default), so graph defs can use it with no compiler at run time. After
  changing a ugen, the library or synthc's code generation, run
  `tools/ugenlib/gen_cpp.sh`; `run_ugenlib_cpp_test.sh` fails until then.
- Live proxies from graph defs: `p <- fn() G {...}` defines a proxy from a
  graphugens graph, registered as a graph def with no compile, so the
  crossfade starts at once; `p <- "name"` uses any def already registered
  (a library def, a `defGraph`, a `defSynth`). In a `G` graph, `drone g`
  reads another proxy. Controls come from the def's inputs, so `set` and
  stored values work the same for every kind of source, and one proxy can
  switch between kinds. Cookbook chapter 13, "Synths from precompiled
  ugens", covers graph defs, widths, shared wavetables and these proxies.
- `graphugens`: graph defs written with the usual ugen names. `import
  graphugens.*` gives `sinosc`, `rlpf`, `comb`, `tremolo`, ... and `+ - * /`
  on graph values (`G`), each adding a library node as wide as its
  arguments broadcast to (the least common multiple of their widths, as in
  a synthdef), so `inlet("in", 2) rlpf(sinosc(rate) * 600.0 + 900.0, 0.2)`
  makes a stereo filter fed by one oscillator. Every `G` has a width;
  `inlet` and `control` take one.
- The ugen library covers `common_ugens.x`, `effects.x` and `instruments.x`:
  477 defs. Every signal function is a `u_` def (its first argument an
  inlet, its parameters controls with specs, maximum delays init-only), and
  the `fx*` effects and the six instruments are whole defs (`u_fxReverb`,
  `u_ksPluck`). Overloads with different parameters are numbered:
  `u_lag` is `lag(x, t)` and `u_lag_3` is `lag(x, u, d)`.
- `echo`, `pingpong`, `multitap`, `matrixDelay`, `dampcomb`, `granulator` and
  `pitchShift` take their maximum delay (or window) as a signal known at
  init, not only a `Float`.
- The ugen library has the comb, all-pass and plain delays, one def per
  interpolation: `u_combn`, `u_combl`, `u_combc`, `u_combLagrange`,
  `u_combSinc`, and the same for `alpas` and `delay` (`u_delayl`, ...).
  Their `maxDelayTime` is an init-only input, given in `newNode` or as a
  graph def's value or inlet; the delay and decay times are controls, so an
  LFO can be patched into them. The kinds without interpolation read a
  fixed delay, so their delay time is init-only too.
- Init-only controls: `initControl(name, spec, shape)` makes an input the
  synth reads once, when the node is made, like SuperCollider's
  `maxDelayTime` or an initial phase. It is init rate, so it can be a
  `delayVar`'s maximum. `newNode(def, id, args, values)` gives any input a
  starting value from before the node first runs, and is the only way to set
  an init-only one: a bundle that sets or connects one later is refused
  (`errInitOnlyInput`). Plugins mark these inputs `tzpl_initRate`;
  `defInputs` reports them as `initOnly`. A graph def's inlet that feeds an
  init-only input is init-only too, and passes its value to the inner node
  before that node's init (inner nodes are now initialised after their
  inputs are wired, so they also see the graph def's fixed values).
- Def names that start with `u_` are reserved for the ugen library:
  `defSynth` and `defGraph` refuse them.
- A buffer or sample bank read takes a `shape` (it was `chans`, a count):
  the buffer channels read, broadcast against the index as any operand is. A count is a row, as
  before; `[2, 1]` puts the channels on the first axis, so a row of n
  positions reads [2, n].

### Changed

- A buffer read makes one read for each channel of its index. An index of
  several channels used to read at the position in its first channel only,
  so `osc` at 3 frequencies played one. A def that relied on that reads
  more channels now.
- The maximum delay of a `delayVar` must be a constant or known when the
  node is made (an init-rate signal). One that depends on a control or an
  input is refused; give an explicit bound. (It used to read the input as 0
  when the node was made, so the line was the shortest size.)
- The random numbers `pink(n)` draws for n above 1 come in another order;
  its spectrum is the same.
- `combn`, `delayn` and `alpasn` refuse a delay time that is not a constant
  or a value known when the node is made. Use `combl`, `combc`, `delayc`,
  `alpasl` or `alpasc` for a delay time that changes.

- `ksPluck` (instruments.x) plays about 10 dB louder, as loud as `wtLead`
  at the same amp; it was 11 dB quieter than `wtLead` and 17 dB quieter
  than `resonBank`. Existing scripts that use it get 10 dB louder; to keep
  an old balance, scale its amps or its gain by 0.3. The noise attack peaks
  about 17 dB above the ringing string, so a chord of loud notes can reach
  full scale.
- The music libraries demo (`examples/music_fx_demos.x`) is replaced by
  two pieces: `examples/music_media_piece.x`, a through-composed piece in A
  minor written with `music.media`, and `examples/music_job_piece.x`, a
  dissonant, distorted piece whose form `music.job` chooses anew on every
  run, with a drum kit defined in the example.

### Fixed

- `spectralChain` effects were silent no-ops: the processed frame never
  reached the inverse FFT, the body read the previous hop, two chains of
  the same size shared a frame, and an identity body had a gain of
  fftSize/hopSize. They now work, with an identity body being the input
  delayed by fftSize, and new helpers (`specMag`, `specPhase`, `specPolar`
  and others) for writing them.
- `at()` and `after()` on the default clock fired their handler twice, or
  again and again at the same beat, which hung NRT renders and could crash
  a live session. They fire once.
- `music.play`'s `replace` played everything after it late (a replace at
  beat 1.3 was not heard until beat 3.0), and cut held notes at the call.
  The new sequence now starts on time, and the old one plays up to the
  switch.
- A meter or scope on a node that is not running (cut off, or not yet
  connected) shows silence. It froze at the node's last level.
- In an offline (`--nrt`) render, notes and other changes that a clock
  handler or a coroutine scheduled at its own beat (`getBeats()`, or after
  `await delayBeats`) play on that beat's sample. Before, they landed on
  the next buffer boundary, up to one buffer late; live playback was
  already exact.
- A crossfade on an input that several sources are connected to now fades.
  Before, `setInputX` changed the held value under a mix that kept playing,
  and `disconnectInputX` cut the mix at once. Such an input now fades like
  one with a single source, and the hidden mixer is released when the fade
  ends.
- A graph def node sized by the graph def's own argument crashed when the
  inner def was not built for sizes 1, 2 and 3 (the widths of its outputs
  were found by asking for those sizes); they are now found from the
  first sizes the def was built for.
- A graph def inlet that fed inputs of different widths took its shape from
  the first, so a 1-wide control feeding a stereo node and then a mono one
  was refused ("shape 2 does not broadcast to 1"). The inlet now takes the
  shape of the input every other one broadcasts from.
- Fraction and Complex globals and dynamic variables were not garbage
  collection roots: they are stored boxed, but their slots were laid out as
  two-word inline values with no root flag, so a collection could free the
  value and later allocations reuse it. `common_ugens`' `kSecsToMin` (1/60)
  read as garbage in long sessions, which put a wrong constant into
  `bpmhz`, `bpmnn`, `bpmoct` and `bpmcents`.
- A module's Fraction or Complex global read qualified (`m.k`) loaded the
  box's pointer as the value; it is unboxed now, as an unqualified read is.

- A filter fed an affine expression of its input, such as `lfsaw * 0.3`,
  could compute wrong samples while its parameters held still (in its block
  state-space form, which assumed no constant terms). It now runs as the
  plain recurrence.
- A def with an instantiation argument whose default made its ports single
  values (`arg("chans", 1)`) refused every other value.
- A template from another module could not read a global its own module
  imports when it was called from another of that module's templates (as
  `filters.x` does with `twopi`), unless the caller imported it too.
- The garbage collector could free a value a program was still using, which
  showed as corrupted strings, wrong results or a crash, at places that moved
  with unrelated edits. Two causes: local variables of a loop body after an
  `if` that ends in `continue` or `break`, and arguments passed for
  parameters that have a default value.
- `ustepz`, `ssqrt`, `spow`, `sigmoid0`, `sigmoid1`, `sigmoid5`, `bswarp`,
  `swarp`, `warp_asin` and `warp_asin_r` (common_ugens.x) compile; they called functions that did not
  exist or were not supported.
- Integer signal expressions with literals keep integer arithmetic:
  `(n + 12) >>> k` computed the sum in floating point, and `(n - 1) & 255`
  was refused.
- `isuni`, `isbi`, `zapgremlins`, `trDiv` and `pan` with a constant position
  (common_ugens.x) compile, and a buffer write can be used as a signal.
- `combn` and `alpasn` with a delay time from a control made a line of at
  most 128 samples, whatever the control, and one for an audio-rate delay
  time did not compile.
- An initial value that depends on an input (`z1(x, i)`) is the input's
  initial value. It was 0. It is the value `newNode` gave the input, else its
  spec's init. Inside a graph def, an inner input that another inner node
  feeds reads its spec's init there, as a top-level input does before a
  connect.
- `fadeout` with times shared by several channels could crash.
- A value found by a sample bank lookup outside a voicer follows the bank
  when one is loaded. Anything computed from it stayed as it was when the
  node was made, with no bank.
- A buffer with fewer channels than a def reads repeats them in order when
  their number is not a power of two.
- In a voicer whose body has control flow or several channels of state, a
  value computed once outside the voicer can be used inside it; the def did
  not compile.
- A comparison of two constants in a synthdef gives 1 when true, as one of
  signals does. It gave -1.
- `xs @ f` with an untyped lambda (`let f = fn(j) { ... }`) maps `f` over
  the elements. Before, the `@` was ignored and `f` received the whole
  array, so a body like `if (j > 0.0) ...` failed with "If condition must be
  bool or int".
- In the REPL and the app editor, re-running a call to an untyped lambda
  whose body failed to type-check reports the error again. Before, the second
  run skipped the check and ran the ill-typed body, giving wrong results (an
  `if` on an array always took its `then` branch).
- Cartesian `@1`/`@2` on a lambda value (`h(xs @1, ys @2)`) builds the
  nested product, as it does for named functions. Before, it silently zipped.
- A bare `@` with nothing to map over (`let g = f @;`, `let ys = xs @;`) is
  a type error. Before, the `@` was dropped and `g` was simply `f`. To make a
  mapping function, write `fn(xs) { xs @ f }`.
- Cartesian `@1`/`@2` mapping over a `List`, an `@@` depth combined with a
  cartesian dimension, and a dimension with nothing marked for it (`@2`
  without `@1`) are type errors. Before, they segfaulted or produced garbage
  values, in named functions, lambda values, and binary operators alike.
- In the REPL and the app editor, an input that fails to compile no longer
  leaves its bindings behind. Before, they stayed declared without a value:
  after a failed `let g = f @;`, calling `g` crashed the app; after a failed
  `let a = 5; let b = 1 + "x";`, `a` read 0; and a failed redefinition of
  `x` changed its type over the old value. Now each name is undeclared or
  keeps its previous binding. Imports in a failed input still take effect.
- Element-wise `&&` and `||` give correct results. `[true, false] @ && true`
  gave `[true, true]`: each element pair was added as integers instead of
  and-ed. Without `@`, `bs && true` over an array of Bools returned a single
  `true` instead of mapping; it now maps one level, as comparisons do. A
  collection whose elements are not Bool or Int is a type error. Scalar
  `&&` and `||` still short-circuit.
- Graph edits scheduled inside one block land at their exact sample in
  every case. The engine now runs the nodes up to each edit before applying
  it, instead of sorting the whole block once. Before, two edits in one block
  that needed opposite node orders (A feeding B, then B feeding A) made a
  false feedback loop, and one link came out a sample late (a block late
  with `feedbackMode` block). Edits on integer signals, `disconnectOutput`,
  `disconnectNode` and `freeAllNodes` now land at their sample too, instead
  of at the block start.
- A scheduled edit inside a feedback loop no longer drops a sample into the
  loop at the start of its block; an integrator lost its whole sum there.

## v0.3.0 (26 October 2026)

**The block engine** -- the audio engine and the synth compiler were
rebuilt to process audio in blocks (64 samples by default) instead of a
sample at a time. Synths and effects use 1.3x to 3.5x less CPU (an echo
3.5x, a 12-voice plucked string 2.5x, a chorus 1.9x;
`benchmarks/block_engine/`), and timing stays sample-accurate.

**Breaking** -- see [Migrating to the Block Engine](https://lfnoise.github.io/tzpl/Block_Engine_Migration.html)
for what changed and the code to change.

- Plugin ABI v3: synths compiled before this release must be recompiled
  (`defSynth` does it; the engine refuses old plugins). The ABI's
  `process(synth, offset, n)` runs a block; ports are per-channel buffers.
- `setControl` and control descriptions are gone. A synth's parameters are
  inputs: `control(name, spec)` declares an input with a range and default,
  set with `setInput` / `setInputAt` / `setInputBox` (stepped or ramped),
  `setInputX` (crossfaded) or `impulseInput`, or fed by connecting another
  node's output to it. `ui` widgets attach with `bindInput`.
- Signals are tensors with a shape, and every integer argument of a shape
  operation is an axis: `sum(n)` no longer folds a row into n groups, and
  `transpose(n)` and `mixTo` are removed. A stereo mixdown is a sum along
  an axis (`[l, r] stack sum(-1)`, or a voicer's voices `sum(0)`); `reshape`
  gives a flat row the dims to fold.
- The C++ `synthdef-compiler` is retired, and synthc is the only synth
  compiler. Its entry point takes the plain name: `defSynth` (with
  `defSynthStrict` and `defSynthChecked`) compiles with synthc, as
  `defSynthX` did. `defSynthX`, `defSynthXStrict` and `defSynthXChecked`
  still work and do the same.

**New**

- Feedback between nodes: a connection may form a cycle (a node feeding
  itself, directly or through others). The cycle runs a sample at a time
  with a one-sample delay, as before, or a block at a time with
  `feedbackMode(silo, FeedbackMode.feedbackBlock)`.
- Voicers skip finished voices: a released voice stops costing CPU once its
  body's `doneWhen(cond)` holds, or once its output has been silent for
  `voicer(n, body, silence)` seconds (default 0.2; 0 turns skipping off).
- Notes are a `notes` input on the voiced synth; `noteSetParams` can ramp a
  sounding note's parameters.
- Shapes and tensor constants: a shape is a `Shape` or its dims (`AsShape`),
  so `control("gains", spec, [4, 2])` and `urand([3, 2])` work; constants
  of any shape are `tensor([2, 3], values)` or nested arrays,
  `tensor([[1.0, 2.0], [3.0, 4.0]])`.
- Shape operations along any axis: `take`, `drop`, `stride`, `slice`,
  `rotate`, `reverse`, `transpose`, `reshape`, `join`, `stack`, `reduce`,
  `scan`, `sum` and kin, `at` and `put`.
- Nested array literals without the inner brackets: a run of n semicolons
  closes n levels of nesting, so `[1, 2, 3; 4; 5, 6]` is
  `[[1, 2, 3], [4], [5, 6]]` and `[1, 2; 3, 4;; 5, 6; 7, 8]` is
  `[[[1, 2], [3, 4]], [[5, 6], [7, 8]]]`. Handy for tensor constants:
  `tensor([1.0, 2.0; 3.0, 4.0])` is a 2x2.
- Values computed from inputs (filter coefficients, pitches) are recomputed
  only when the inputs change, and recurrences such as filters and phasors
  run as block-wide scans or state-space forms; `defSynthStrict` (or
  `TZPL_STRICT_RECURRENCES=1` for every synth) keeps every recurrence in its
  plain sample order for reference renders.

**Fixed**

- A `let` or `var` inside a function whose name matched a global also
  overwrote that global. When the global held an object this crashed the
  app (running the cookbook chapters, then `sc2_examples_1.x`); otherwise
  the global silently changed. Present since before v0.1.0.
- A crash in long renders and live sessions that play scores
  (`music.play`): a list built from a coroutine (`coro toList`, which
  `score` uses) could be freed by the garbage collector before it was
  returned, and the player read it later. Several other places where an
  incremental collection could free a value still in use (`Ref` updates of
  structs, dynamic variables, resumed coroutines, lazy lists) were fixed at
  the same time.
- `detachVM` left the silo running its tasks and actors on the VM being
  deleted: a stopped silo melody could play one more note after
  `allNotesOff`, which then hung, and the freed VM memory was written to (a
  likely cause of rare app crashes). The silo's tasks now stop with the VM.
- Engine, `ui` and synthdef errors -- a note sent to a node that does not
  exist, `newNode` of a def that is not loaded, a silo compile error -- now
  appear in the app's output pane. They went only to the terminal before,
  so in the app such a mistake was silent.
- Running a cell in a notebook you had not edited could mark it unsaved, so
  opening another file asked to save. It happened when a notebook's saved
  history lagged its cells; such a notebook now opens with its content
  recorded in the history, and the shipped notebooks were re-saved.
- The example notebooks are ported to the block engine, and each cookbook
  chapter runs on its own: chapters 3 and 4 define the synths they play
  (they were silent unless chapter 2 had run), and chapters 5 to 8 and 10
  play on their own nodes (501, 600, 701, 801, 1001 and 1002) instead of
  colliding with chapter 3's node 101 (`errNodeIDAlreadyTaken`). Their stop
  cells free the nodes, so a chapter can be run again.
- Links in the body text of the migration guide, SynthDef guide, Builtin
  Functions, Music Libraries and Standard Library pages use the page's
  accent color instead of the browser's default dark blue, which was hard
  to read on the dark theme.
- Building a signal outside a synthdef graph (`let s = fill(...)` at top
  level) is now an error naming the problem instead of a crash.
- Importing two modules that both define a type of the same name
  (`synthdef` and `music.shape` both have `Shape`) and then using the bare
  name is now an "ambiguous type" error that names both modules, instead of
  silently picking one.
- In a voicer whose voices run as SIMD lanes, a view (`take`, `drop`,
  `slice`, ...) of a per-voice value read voice 0's channels for every
  voice.
- A template function, or a function without a declared return type, is
  type-checked when it is first called -- and it was checked seeing the
  caller's local variables. A caller with a parameter named like a
  function the body calls (`chans`, `size`, ...) broke the body with a
  confusing "No matching overload for 'call'"; a body first used inside a
  loop accepted a stray `break`. Such bodies now see only their own scope.
- A top-level `var` is now one variable everywhere. Top-level code used to
  read and write a private copy, so a function's `count = count + 1` was
  invisible at top level, a top-level assignment was invisible to functions,
  and a lambda saw the variable's first value. Scripts that count failures in
  a function and test the count at top level now see the real count.
  Closures over a `var` share it, at top level as inside functions; capture a
  `let` copy for a snapshot.
- Mixing `f32` and `f64` signals in a synthdef no longer fails with
  "intersected to empty". An `f64` phase minus an `f32` oscillator, an
  `f32` control times an `f64` playhead, a comparison or `select2` between
  the two -- all now widen to `f64`, as the SynthDef guide always said, in
  both compilers. The result is exactly what writing the casts by hand
  gives; synthdefs that compiled before are unchanged. (#16)
- A cast on a literal now sticks: `1.5 f64` stays `f64` when the compiler
  folds it into another constant, instead of quietly reverting to `f32`.
- `-2.0 * abs(x)` (any negative constant or control times `abs(x)`) came out
  positive: an algebraic rewrite assumed the factor was non-negative. (#13)
- A file named after a library module that imports it -- a notebook saved as
  `live.x` doing `import live.*` -- now gets an error that says the file
  hides the library module and should be renamed, instead of "Circular
  import detected". Errors at an `import` inside an imported module now also
  point at that module's line. (#15)

## v0.2.6 (24 October 2026)

**Fixed**

- Integer-only operators (`%`, `//`, `&`, `|`, `^`, `<<`, `>>`, `>>>`)
  applied element-wise over arrays, lists, pvecs and tuples silently
  computed `+` instead: `[5, 6] & 3` gave `[8, 9]`. They now apply the
  real operator at any nesting depth, with implicit or explicit `@`
  auto-mapping. Float, Complex or Fraction elements are now a type error
  rather than reaching integer arithmetic, and `//` can be overloaded for
  your own types like the other operators.
- A lambda's declared return type was never checked against its body:
  `fn() S { 140 }` crashed with no diagnostic. It is now a type error,
  for plain and template lambdas and template functions alike, matching
  named functions.
- A synthdef whose output is a constant (`fn() S { 140 scalar }`) could
  not be played or patched -- `play` failed with "engine error 20", and a
  live proxy with "swap bundle rejected". Such outputs are now audio rate
  in both synthdef compilers.

**Changed**

- "No matching overload" errors now cover every piece of syntax that
  dispatches to an overloadable function: binary and unary operators,
  `x[i]`, `x[i] = v`, calling a value, and `<-` / `->`. The message names
  the supplied types, the built-in forms, the overloads you have declared,
  and the declaration that would make the code type-check. Previously some
  of these reported only the built-in form (e.g. "'<-' requires a Ref on
  the left side") even when the real problem was an unmatched overload.

**Docs & Examples**

- The tutorial, FAQ, cookbook and SynthDef guide no longer claim that a
  playing node hot-swaps to a redefined def. Redefining affects only nodes
  started afterwards; use a live proxy (`ndef` / `<-`) to crossfade a
  running sound into a new definition.
- The SynthDefs example notebook gains a mouse-swept noise cell
  (`sweepyNoise`), ported from a sapf one-liner.

## v0.2.5 (14 September 2026)

**Changed**

- Live-coding proxies no longer wait on a compile for anything but your
  own definition. A proxy's anchor (its stable summing point) and monitor
  (its fadeable path to Audio Out) used to be generated synthdefs, each run
  through clang, the linker and `dlopen` once per channel count per
  session -- and the anchor was built three times over by `<-`, `play` and
  `meter` racing into it -- so the first sound from `drone <- ...; drone
  play` arrived some four seconds after the cell. They are now the engine's
  native `_wire<N>` / `_gain<N>` node defs (`audio_engine.wireDef` /
  `gainDef`), registered on first use at any width, so the only thing that
  compiles is the definition you wrote.
- Plugin compiles use a precompiled header of the fixed preamble every
  generated synthdef starts with (the plugin ABI, matrix, random and delay
  headers plus the standard headers), which was most of the cost of a
  compile: a typical synthdef now takes ~60 ms of clang instead of ~500 ms.
  The PCH lives in `~/tzpl-build/pch/`, keyed by a hash of the headers,
  flags, compiler version and the headers' modification times so it
  rebuilds itself after any of those change, and a compile that fails with
  it is retried without it. Net
  effect for `live`: a redefine lands in roughly 200 ms, of which about
  100 ms is macOS's Gatekeeper assessment of the freshly written dylib
  (`syspolicyd` scans every new Mach-O and consults Apple's notarization
  service) rather than anything under our control.

**Changed**

- The scheduling panic (the status bar’s “clear schedulers” button)
  now also stops delay-driven silo actors -- a `spawn`ed actor looping on
  `await delay` (the generative-sequence pattern in Cookbook §7) was left
  running because its timers live in the silo VM’s async queue, not the
  task scheduler. It is also scriptable now as `panicSchedulers()`.

**Fixed**

- A silo module (siloLoad / siloEval) that did `import audio_engine.*`
  failed to compile with `siloLoad: compile error` -- the same for
  `import std.fs.*` and other modules that define NRT wrappers. Importing
  such a module type-checked every wrapper body against the silo's
  real-time restriction, so a wrapper the silo never calls (e.g.
  `loadSampleBank`) failed the whole load. A non-RT-safe function may now
  be *defined* in an imported module compiled for a silo; only an actual
  call to one from silo code is rejected. A companion bug is fixed too: a
  silo's own top-level code was not being RT-checked at all (the persistent
  incremental checker captured its real-time flag before its target was
  current), so a silo that called a non-RT-safe function slipped through --
  it is now correctly rejected.
- `siloLoad` / `siloEval` compile errors are returned in full through the
  result Future, not just printed to the console, so the app's output panel
  shows the actual error (with its source line) instead of a bare
  `siloLoad: compile error`.
- A top-level `await delayReal` / `await delayBeats` in an offline (`--nrt`)
  render script hung forever. The render clock is driven by the render
  thread only after the setup script returns, but the await parked that
  script waiting for the clock to advance -- a deadlock. The render now
  drives its clock (rendering and writing output blocks) while the setup
  script is parked in such an await, so the delay resolves at logical
  render time as documented; an await whose deadline falls past the render
  duration is released when the render ends. (The idiomatic pattern -- a
  render-clock-driven `coro fn ... yield` -- was unaffected.)
- Evaluating `drone <- ...; drone play;` (Cookbook §12.1) produced no sound
  unless the cell also contained an `await`. A fire-and-forget async call --
  which is what `<-` and `play` are -- resolves its background compile on
  the I/O worker thread, but resolving a future only moves its waiters to
  the ready queue; with no top-level `await` anywhere, nothing drained that
  queue, so the continuation that swaps the compiled source into the proxy
  never ran. Cross-thread resolvers (the async I/O worker, the tempo
  scheduler) and each REPL/cell evaluation now drain ready continuations
  when no evaluation is on the stack to do it.
- A call in return position inside an `async fn` -- `return f(x);`, or a
  trailing `f(x)` -- was compiled as a tail call, which replaced the async
  frame; when `f` returned it jumped to that frame's null return address
  and the process crashed. Tail calls are no longer emitted inside async
  fns (their result must go through the Future). In the app this was
  `drone play` evaluated a second time while already playing: the "adjust
  the volume" branch of `play` is exactly such a return.
- `play(proxy, events)` issued while the proxy's definition was still
  compiling -- Cookbook §12.4 run as a single cell -- read an empty
  parameter list, warned that the proxy had no noteParams, and then played
  every note at the spec defaults (all 440 Hz) once the sound existed. The
  player now parks the sequence and derives its Voice the moment the
  definition lands, so the pattern starts as written; `replace` and
  `enqueue` during that window park likewise.
- A synthdef could delete its own freshly built dylib before loading it
  (reproduced locally as a silent live-coding session: `live: anchor def
  failed: ... failed to load plugin`; the likely cause of one reported on
  the forum). The
  build revision counter was seeded from disk once per process; if another
  tzpl process (a second app instance, a CLI render, a test run) sharing
  `~/tzpl-build` had since written higher-numbered revisions of the same
  def, the new build was numbered below them and the keep-three-newest
  prune removed it a moment before `dlopen`. The counter is now re-synced
  with the disk before every build and the prune never touches the
  revision just built.
- The source tree failed to compile on Fedora (reported by a user): a
  newer libstdc++ no longer pulls in `<climits>` or `<unistd.h>`
  transitively, so `INT_MAX` in the type checker's "did you mean" typo
  suggestions and `usleep` in the NRT `_sleepMs` bridge were undeclared.
  The missing `<climits>` includes are added, and `usleep` is replaced
  with the standard `std::this_thread::sleep_for`.

## v0.2.4 (13 September 2026)

**Fixed**

- The macOS builds shipped in v0.2.0 through v0.2.3 required macOS 15.6
  (the machine they were built on) rather than the intended macOS 13.3
  floor, so the app refused to launch on Ventura, Sonoma, and early
  Sequoia. The 13.3 pin in `CMakeLists.txt` was guarded by "unless already
  set", and a build directory configured before the pin existed had the
  host's version cached, which silently won. The deployment target is now
  forced from `TZPL_MACOS_DEPLOYMENT_TARGET` (default 13.3) on every
  configure, and `make_dist_dmg.sh` refuses to package a binary whose
  Mach-O `minos` is above the configured floor. The DMG is Apple Silicon
  only, as before.

## v0.2.3 (13 September 2026)

**Fixed**

- A distribution example's imports of its sibling modules failed in the
  app: opening `examples/sc_conversions/sc2_examples_1.x` and running it
  stopped at `import sc2_common.*;` with "Cannot find module". Examples
  open as unsaved copies so an edit is never saved back into the
  distribution folder, and a copy had no path for document-relative
  imports to anchor to. A copy (editor tab or detached notebook) now
  anchors to the example it was opened from, while Save still asks for a
  location. The CLI had the same gap for a bare filename: `tzpl foo.x` run
  from inside foo's directory skipped the sibling lookup because the path
  had no directory component; it is made absolute first now.
- A plain lambda written inside a `coro fn` lost its trailing-expression
  return since the v0.2.2 anonymous-coroutine fix: the "no implicit return
  in a coroutine body" rule keyed on the enclosing function rather than
  the lambda itself, so every `fn() T { expr }` nested in a coroutine
  returned nothing. A live session's `define(px, fn() S { ... })` graph
  functions hit this -- the defs rendered silence and a voicer def
  reported no noteParams. `async fn` lambdas already keyed on their own
  flag; coroutine lambdas now do too.
- The C++ synthdef compiler silently dropped a delay write that lived only
  inside a bare `if_` (`if_(trig, fn(){ y <- white(1) })`, the lfnoise
  shape): the control-flow node had no consumers, so `findGraphCuts` marked
  it Unused and dead-code removal swept the whole branch, ring buffer
  write included. The synthc port had the fix; the C++ side now keeps such
  a node as a ControlFlow cut, declares its phi result up front (it was
  assigned but never declared), advances a ring buffer's write head where
  the write runs rather than where the buffer was declared (so a
  conditionally written buffer holds the last N written values, as the
  lfnoise generators need), and shares delay lines fed the same signal the
  way synthc always has (its merge pass had keyed on the writer node and
  never fired). The `nestedDelayVoicer` codegen validity case, left failing
  on purpose, now passes byte parity on both compilers.
- Building from source on Linux failed since v0.2.2 with "redefinition of
  'ec'" in `synthdef_compile_link.cpp`: the Linux-only Sleef staging block
  redeclared a variable that the v0.2.2 error-handling rework had hoisted
  to function scope. The block now shares that variable and reports a
  failed Sleef header or library copy as a proper error instead of
  ignoring it. The Linux CI jobs are now required, so a Linux-only build
  break fails the workflow instead of hiding behind a green badge
  (issue #11).
- `play` on a def whose `defSynth`/`defSynthX` is still compiling waits for
  it instead of creating a node against a def that does not exist yet
  (silence, plus a bare "errNodeDefNotFound" in the console). The compile
  FFI tracks in-flight compiles by def name and `play` awaits the one for
  its def, if any; `synthDefReady(name)` exposes the same future. A
  `newNode` for a def that is not loaded at all now says so by name, with
  the usual cause.
- An anonymous coroutine (`coro fn() Float { ... }()`) whose body ended in
  a trailing expression, if-else, or match crashed the process when it
  finished -- so a `go` task that ran to completion took the app down with
  it. The lambda code path compiled the trailing expression as a return,
  which popped the coroutine's frame and jumped through its null return
  address; it now falls through to the coroutine's done path, as a named
  `coro fn` always did.

## v0.2.2 (7 September 2026)

**Fixed**

- Widget values set from Tzopilotl code (`setValue`, `setNotes`, a fresh
  `control(node, ...)` binding) reached the engine only after the next
  click or drag in the app. The dispatcher that forwards widget values
  stops its timer when idle and was woken only by GUI events, so a
  sequencer coroutine driving a synth through its control widgets stayed
  silent until the user touched something. Code-side changes now wake
  it.
- The examples await their synthdef compiles. `ui_piano_roll.x` played
  before its def existed and was silent, with "errNodeDefNotFound" in
  the console; `instrument_synthdefs.x`, `effect_synthdefs.x`, and
  `note_synthdefs.x` returned from import while their defs were still
  compiling, so `instrumentTest.x` lost its first instrument the same
  way. Every `defSynthX` in those files now carries the `await` the docs
  prescribe; a single worker compiles the defs in order either way, so
  nothing gets slower.
- Headless `--wait` now waits. It kept the process alive only while a
  message listener was active, so a `--nogui --wait` script driving the
  tempo scheduler exited after the first scheduled callback.
- The release app crashed the moment a synth definition was compiled on
  any machine other than the one it was built on. Compiling a synth stages
  the plugin headers (`tzpl_plugin_abi.h` and friends) into `~/tzpl-build`,
  and the release build took them from the build machine's source tree;
  when that path did not exist the filesystem error escaped the compile
  worker thread and aborted the process. The distribution folder now ships
  those headers in `include/`, found relative to the app like `modules/`
  (or via `TZPL_HOME`), and a missing header directory is reported as a
  compile error for that synthdef instead of a crash.
- Inline REPL results are boxed correctly: a `Complex` value no longer
  prints as nil, and a `Fraction` value no longer crashes the REPL.

**App**

- Find in Files (Cmd+Shift+F): the sidebar swaps its file tree for a Find
  face, Xcode-style, listing every match across the open folders' documents
  and the editor tabs (unsaved text included), grouped by file with the
  matched span highlighted. Clicking a hit opens the file and selects it;
  Escape returns to the file tree. The sidebar column now has Files / Find
  tabs.
- Find Definitions (Cmd+Shift+J): every definition of the name at the
  caret that is in scope -- enclosing blocks first, then the file's top
  level, then the modules it imports (following `export` re-exports and
  `as` aliases; `mod.name` looks only in `mod`). Lists overloads,
  parameters, `let`/`var` bindings, enum cases, and type declarations. A
  name with no Tzopilotl source is named for what it is: a built-in
  function, or a foreign function of the bridge's native module.
- FFI Guide, Audio Engine: a new Buffers & Sample Banks subsection
  (`resizeBuffer`, `loadBuffer`, `fillBuffer`, `loadSampleBank`,
  `sampleZone`), the shared-input functions, the `TapMode` enum and the
  missing `Err` cases, and a function index listing every `audio_engine`
  function with its section and thread class.
- The Find bar and Find in Files share a match-mode popup: Contains,
  Matches Word, Starts With, Ends With, and Regular Expression (with
  `$1`-style groups in replacements), each with the case toggle.
- Sidebar roots that share a name are told apart: each shows the shortest
  run of parent directories that differs, dimmed after the name
  ("modules  .../tzpl_1/tzpl/lang" next to "modules  .../tzpl_2/tzpl/lang"),
  so a source tree's stdlib and an installed distribution's no longer look
  identical.

## v0.2.1 (4 September 2026)

**App**

- Distribution examples open cleaner: an unedited example copy no longer
  prompts to save when the app closes, and clicking an already-open example
  in the sidebar switches to its tab instead of opening another copy.
  Editing a copy marks it modified (asterisk) and prompts on close as
  usual, and Save still asks for a location outside the distribution
  folder.

## v0.2.0 (4 September 2026)

**Language & VM**

- `clear!` builtin empties an Array, Map, or Set in place; `append!`
  bulk-appends an array or list to an array in place (the mutating analogue
  of `$`); `isEmpty` answers emptiness for every collection `length` covers
  (arrays, lists, maps, sets, strings, ranges, persistent vectors/maps).
  `isEmpty` on a `List` is O(1) and safe on infinite lists.
- Stdlib modules (`music.play`, `music.spans`, `live.proxy`, `std.strings`,
  `synthc`) rewritten to use `filter`, auto-mapping, `drop`, `clear!`,
  `append!`, and `isEmpty` in place of manual loops.

**Libraries & Examples**

- `music.job` gains `realizeCo`, an incremental realize in the HMSL-player
  style: the hierarchy is walked lazily as the player pulls events, so
  selection decisions are made just-in-time (one event ahead of playback)
  and handing a huge form to `play` costs tree depth up front, not the
  whole form.

**Platform**

- Linux support: the interpreter, synthdef compiler (including runtime
  plugin compilation to `.so`), audio engine (ALSA/JACK/PulseAudio via
  RtAudio auto-selection), bridges, headless `tzpl_app`, and the JUCE app
  now build and run on Linux with Clang 19+. `docs/LINUX.md` covers
  requirements, the Docker dev environment (`dev/linux/Dockerfile`), and
  real-time configuration. The Dear ImGui GUI remains macOS-only; on Linux
  the JUCE app is the GUI, and it now also feeds the `mouseX` / `mouseY` /
  `mouseButton` ugens there.

## v0.1.0 (3 September 2026)

**Language & VM**

- `panic` builtin, and error halts that actually halt -- `defSynth` /
  `defSynthX` now fail loud instead of continuing on a broken graph.
- `Int / Int` fuses into a single `DIV_INT_TO_FRAC` opcode, speeding up
  Fraction-producing division.
- Module initializers run even when the importing REPL evaluation fails.

**SynthDefs & UGens**

- Integer bit operations work end-to-end in synthdefs, with indexed delay
  state and an in-place `put` peephole optimization.
- The pink-noise family: SuperCollider-style `pink` (plus `blue`, `violet`,
  `red`, `gray`, `white` refinements) with corrected Kellett filter state
  reads.
- `d(0)` resolves to the written signal -- a delay of zero, as expected.
- Voicer fixes: non-power-of-two voice counts no longer silence voicers;
  per-voice shape is kept through `PhiNode` with a voicer target;
  C++/synthc compiler parity on the `instruments.x` voicers.
- `fadeout` ugen -- the fixed-time companion to `fadein`.

**Engine & Control**

- `setControl` by control *name* (not just index) across the engine, OSC,
  and NATS interfaces.
- NRT renders honor `setTempo`; UI bindings inside renders stay quiet.

**Libraries & Examples**

- `instruments.x`: a note-playing instrument synthdef library
  (Karplus-Strong pluck, wavetable lead, resonator bank, sample players),
  documented in a new Music Cookbook chapter.
- `examples/music_fx_demos.x`: three multi-section demos tying the music
  dialects, instruments, and effects libraries together in one persistent
  node graph -- also rendered in the site gallery.

**App**

- Manageable panel windows: sizing, tiling, tabs, and Cmd+` cycling.
- `.x` files opened from Finder open in the editor, not the notebook.

**Project**

- Open-source release housekeeping: GPLv3 licensing, contribution and
  security policies, third-party notices.
- The documentation site (this site): landing page, unified shell, ⌘K
  search, per-chapter guide pages, and the audio gallery.
