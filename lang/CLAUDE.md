# Tzopilotl -- Statically Typed Real-Time Interpreted Language

A statically typed, real-time safe interpreted language designed for audio and signal processing. Features a direct-threaded register-based VM, TLSF O(1) allocator, incremental bounded-pause GC, source-to-sink type inference, auto-mapping, and a file-based module system.

See `Theory_of_Operation.md` for detailed design rationale.
See `docs/Tzopilotl_by_Example.html` for comprehensive syntax documentation.

## Building

Built as part of the top-level CMake project. From the project root:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)
```

Targets: `tzpl` (CLI executable), `tzpl_lib` (static library).

## Testing

```sh
cd lang/tests && bash run_tests.sh
```

~480 tests in `.x` files with `.expected` golden outputs, organized across 31 subdirectories. Flags: `--verbose`, `--filter <pattern>` (substring match on test path), `--update` (update golden files), `--stop-on-fail`.

## Running

```sh
./build/lang/tzpl              # Start REPL
./build/lang/tzpl program.x    # Run a script
./build/lang/tzpl -I path      # Add module search paths
```

Module imports resolve in order: the importing file's directory, `-I` paths,
`$TZPL_PATH` (colon-separated), then the stdlib. The stdlib is discovered
automatically (`src/module_paths.cpp`): `$TZPL_HOME/modules` if set, else the
nearest ancestor of the executable containing `modules/` (an installed
distribution folder), else the source tree's `lang/modules` compiled in as a
dev fallback. Earlier entries shadow later ones, so a project or `$TZPL_PATH`
directory can override a stdlib module.

## Source Layout (`src/`)

### Compiler Frontend
| File | Role |
|------|------|
| `lexer.cpp/hpp` | Hand-written scanner, ~75 token kinds |
| `parser.cpp/hpp` | Recursive descent with Pratt precedence climbing, ~65 AST node types |
| `ast.hpp` | AST node definitions |
| `diagnostic.cpp/hpp` | Error/warning reporting with source context |

### Type System
| File | Role |
|------|------|
| `type_system.cpp/hpp` | Type representation and operations |
| `type_universe.cpp/hpp` | Global type interning and caching |
| `type_checker.cpp/hpp` | Core type checking infrastructure |
| `type_checker_calls.cpp` | Function call type checking and inference (most complex) |
| `type_checker_constraints.cpp` | Generic constraint solving |
| `type_checker_decls.cpp` | Declaration checking |
| `type_checker_exprs.cpp` | Expression type checking |
| `type_checker_infer.cpp` | Return type inference |
| `type_checker_overload.cpp` | Overload resolution (best-match scoring) |
| `type_checker_stmts.cpp` | Statement checking |
| `type_checker_types.cpp` | Type expression resolution |

### Code Generation and Execution
| File | Role |
|------|------|
| `codegen.cpp` | Bytecode generation -- largest file (~8000 lines) |
| `compiler.cpp/hpp` | Main compiler driver, orchestrates all phases |
| `vm.cpp/hpp` | Direct-threaded VM using `[[clang::musttail]]` tail calls |
| `opcodes.cpp/hpp` | ~100+ opcode handler functions |
| `disassemble.cpp/hpp` | Bytecode disassembler for debugging |

### Built-in Functions
| File | Role |
|------|------|
| `builtins.cpp/hpp` | Registration, dispatch, higher-order functions (map, filter, fold, etc.) |
| `builtins_math.cpp` | Math operations (trig, log, power, rounding, special functions) |
| `builtins_array.cpp` | Array operations (indexing, slicing, aggregation, transformation) |
| `builtins_listgen.cpp` | Lazy list generators and combinators (zip, cross, transpose) |

### Values and Memory
| File | Role |
|------|------|
| `value.cpp/hpp` | Object representation, CodeBlock, Word union, type-aware printing |
| `gc.hpp` | `GCObj` base class: color bits, gcTag, immortal flag, all-objects-list link |
| `tracing_gc.hpp/cpp` | Incremental tri-color snapshot-at-the-beginning (SATB) tracing GC; bounded mark/sweep budget driven by `op_safepoint` polls and host rtTick/nrtTick |
| `tlsf_allocator.hpp` | TLSF O(1) real-time allocator |
| `stl_allocator.hpp` | STL-compatible allocator wrapper for TLSF |
| `vm_allocator.hpp` | VM-specific allocator configuration |
| `symbol.cpp/hpp` | Symbol interning (pointer-equality comparison) |

### Module System and REPL
| File | Role |
|------|------|
| `module_compiler.cpp/hpp` | Multi-file compilation, dependency tracking, caching |
| `repl_session.cpp/hpp` | REPL infrastructure (pimpl idiom) |
| `nrt_scheduler.cpp/hpp` | Non-real-time scheduler |
| `nrt_tempo_scheduler.cpp/hpp` | Tempo-aware scheduling |

### FFI and Embedding
| File | Role |
|------|------|
| `tzpl_c.cpp` | C language bindings |
| `tzpl_cpp.cpp` | C++ language bindings |
| `main.cpp` | CLI entry point (REPL, file execution) |

## Standard Library Modules (`modules/`)

General-purpose modules live under the `std.*` namespace (`modules/std/`);
audio-domain modules and the bridge FFI wrappers keep flat names. Documented
in `docs/Standard_Library.html`.

`modules/std/` (import as `std.<name>`):

- `std/strings.x` -- padding, lines, stripping, glob matching, wrapping
- `std/path.x` -- pure path-string manipulation (RT-safe)
- `std/fs.x` -- file-system wrappers over the NRT IO builtins
- `std/result.x` -- `Result<T, E>` error handling
- `std/test.x` -- assertions with stable PASS/FAIL output + testSummary
- `std/json.x` -- Json value enum and printer
- `std/message.x` -- the Msg message value type and `asMsg` constructors
- `std/messageEncoding.x` -- TZB binary encode/decode + zero-copy Reader for `Msg` (format documented in `docs/FFI_Guide.html` §15; layout mirrored from `shared/tzpl_sexpr_bin.hpp`)
- `std/futures.x` -- awaitAll / gather combinators
- `std/thunk.x` -- memoized lazy values (thunk / force)

Flat (audio-domain):

- `common_ugens.x` -- Audio unit generators (oscillators, noise, envelopes)
- `synthdef.x` -- SynthDef integration framework
- `dims.x` -- Symbolic dimensions (`Dim`, `arg`): sizes that depend on a def's instantiation arguments, with exact arithmetic and recorded conditions; re-exported by `synthdef`
- `graphdef.x` -- Graph defs: patch registered defs into a graph that is defined once and played as one node (no compiler needed; the engine's subgraph nodes); its own buffers and sample banks bind to its nodes' (`buffer`, `sampleBank`, `bind`)
- `graphugens.x` -- The ugen library for graph defs under the names of `common_ugens.x`/`filters.x`/`effects.x` (operators on `G`, filters, delays; the rest generated in `ugenlib/wrappers.x`): each call adds a `u_` node as wide as its arguments broadcast to
- `wavetables.x` -- Band-limited wavetable bank generation (for the `osc` family; NRT, uses the fft builtins)
- `dsp_math.x` -- DSP math utilities
- `effects.x` -- Common audio effects: ugen-layer functions (tremolo, chorus,
  phaser, delays, reverb, dynamics, distortion, pitch shift, granulator,
  formant, ...) plus ready-made `fx*()` stereo synthdef graph functions
  (registered by `examples/effect_synthdefs.x`)
- `instruments.x` -- Note-playing instrument synthdefs: ugen-layer voice
  builders (Karplus-Strong string, ringing-filter bank, sample-bank playback
  helpers, standard note params) plus ready-made voicer graph functions
  (three sample players, wavetable lead, resonator bank, K-S pluck;
  registered by `examples/note_synthdefs.x`)
- `filters.x` -- IIR/FIR filter implementations
- `complex_signal.x` -- complex arithmetic over signals
- `actors.x`, `silo.x`, `silo_actors.x` -- engine-coupled concurrency helpers
- `synthc/` -- the Tzopilotl-hosted synthdef compiler port
- `ugenlib/` -- the ugen library: precompiled defs (`u_<name>`, the prefix
  reserved) for graph defs to patch where there is no compiler. `entry.x`
  has the types; `manifest.x` the operators, filters and delays by hand;
  `ugens.x`, GENERATED by `tools/ugenlib/gen_manifest.py` from the signatures
  of `common_ugens.x`, `effects.x` and `instruments.x`, the rest and the
  whole defs (`fx*`, the instruments); `gen.x` defines them all (run with
  `TZPL_UGENLIB_GEN=1`). Rerun the generator after changing a ugen's
  signature; `run_ugenlib_test.sh` fails while `ugens.x` is stale. The
  library's C++ is checked in (`app/ugenlib`, linked into every build):
  regenerate it with `tools/ugenlib/gen_cpp.sh` after changing a ugen, the
  library or synthc's codegen; `run_ugenlib_cpp_test.sh` fails while stale.
- `music/` -- the music libraries (import as `music.<name>`), documented in
  `docs/Music_Libraries.html`: `core`/`event`/`tuning`/`rand` (shared Event,
  Pitch, tunings over any real division of any period), plus four composition
  dialects -- `pat` (lazy-list streams, inspired by SuperCollider Patterns and
  SAPF), `media` (temporal-media algebra, inspired by Haskore), `shape` +
  `job` (shapes and hierarchical forms, inspired by HMSL), `spans` (patterns
  as functions of time, inspired by Tidal Cycles) -- and the player: `score`
  (pure Event -> NoteCmd lowering) + `play` (engine-coupled; needs tzpl_app)

**Conventions**: camelCase names; `!` suffix strictly means "mutates an
argument"; `_` prefix or `private` for module internals. Fallible builtins
return `Option<T>`; `.x` APIs that carry an error message return
`Result<T, String>`. Builtins touching syscalls register `rtSafe=false`
(the type checker rejects them in RT contexts); each module header comment
states whether it is RT-safe.

**Builtin-vs-.x heuristic**: syscalls, new value types, VM-callback hot
loops (sort/map-class), and per-element hot paths become C++ builtins;
protocols, codecs, combinators, formatting, and pure math are written in
Tzopilotl. When in doubt, write `.x` first and promote with a benchmark.

## Language Design Principles

- **Immutable by default**: `let` bindings are immutable. Use `var` for mutable locals, `Ref<T>` for mutable scalar/struct slots.
- **Mutable containers**: `Array`, `Map`, and `Set` are heap objects passed by reference. They support in-place writes via `a[i] = x`, `m[k] = v`, and the bang-suffixed builtins `push!` / `pop!` / `append!` (arrays), `put!` / `remove!` (maps), `insert!` / `remove!` / `pop!` (sets), and `clear!` (all three). The plain `push` / `pop` / `add` / `put` / `remove` etc. remain non-mutating and return new containers. Use `copy` for an independent shallow copy, and `isEmpty` (any collection) instead of `length == 0`.
- **Trailing `!` on identifiers**: the `!` is part of the identifier &mdash; `foo` and `foo!` resolve to different functions. Idiomatically the `!` marks a mutating function, but the convention is not enforced.
- **Source-to-sink inference**: Types propagate forward, not bidirectionally.
- **Untagged values**: 64-bit `Word` union; types are statically known at compile time.
- **Real-time safe**: TLSF allocator, no system allocator calls, no blocking syscalls during execution.
- **Single-threaded VM**: No atomics or mutexes internally. GC runs incrementally within the same thread.
- **Auto-mapping**: Functions expecting scalars automatically apply over arrays/lists.
- **`@` operator**: Postfix operator for explicit depth control, Cartesian products, and data construction.

## Syntax Quick Reference

```
-- Comments use double dashes
/* Block comments are nestable */

-- No colon between param name and type; no arrow before return type
fn foo(x Int, y Float) String { ... }

-- Statements end with semicolons
let a = 10;
var b = 20;

-- A function returns its trailing expression, which carries NO semicolon.
-- `{ x; }` is a statement, so that body returns Void.
fn double(x Int) Int { x * 2 }
fn triple(x Int) Int = x * 3;      -- expression-body form

-- Template functions
fn identity<T>(x T) T { x }

-- Structs (optional trailing semicolon; `,` also separates fields)
struct Point { x Float; y Float; }
let p = Point { 1.0, 2.0 };          -- or Point { x: 1.0, y: 2.0 }

-- Enums (sum types): comma-separated cases, lowercase by convention
enum Shape { circle Float, rect(Float, Float), empty }
let s = Shape.rect(2.0, 3.0);        -- Option<T> { some T, none } is built in

-- Pattern matching: parenthesized subject, `pattern: expr;` arms
match (s) {
    circle(r): 3.0 * r * r;          -- or Shape.circle(r)
    Shape.rect(w, h): w * h;         -- the `Shape.` qualifier is optional
    _: 0.0;
}

-- Private functions start with underscore
fn _helper(x Int) Int { x * 2 }

-- Modules
import math.*;
import utils.foo, utils.bar;

-- Mutable containers: in-place writes
var a = [1, 2, 3];
a[0] = 100;
a push!(4);
var m = ["x": 1];
m["y"] = 2;
var s = Set(1, 2);
s insert!(3);
```

## C++ Coding Conventions

- **Namespace**: `lang` (except FFI exports).
- **East const**: `Record const&` not `const Record&`.
- **Formatting**: `std::print`/`std::format` over iostream.
- **Memory**: Never call system allocator from VM execution path. TLSF for all runtime allocations.
- **Error handling**: `CompileError` struct with message + source location. Diagnostic system for formatted output.

## Editor Support (`editors/`)

- VS Code: `editors/vscode`
- Zed: `editors/zed-tzpl`
- TextMate/Sublime: `editors/Tzopilotl.tmbundle`
- Tree-sitter: `editors/tree-sitter-tzpl`
