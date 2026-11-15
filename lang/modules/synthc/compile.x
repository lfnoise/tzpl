-- synthc/compile.x
-- Driver for the Tzopilotl-hosted synthdef compiler: build the SignalGraph,
-- import + analyze, generate C++, then compile to a .dylib and load it into the
-- engine via FFI. The public entry point is defSynth.

import synthdef.*;
import audio_engine as ae;
import std.result.*;
import synthc.ir.*;
import synthc.importer.*;
import synthc.passes.*;
import synthc.codegen.*;

-- Result of a synthc compile.
enum CompileResult {
	ok String,        -- dylib path
	failed String,    -- error message
}

-- Compile a graph to C++ source (no disk). Returns the generated source, or an
-- "error: ..." string if import/analysis failed.
--
-- Compile a graph to C++ source for plugin ABI v3 (no disk). Returns the
-- generated source, or an "error: ..." string if import/analysis failed.
-- The serial code generator (block-engine M4) computes every node per
-- sample inside process(off, n); rewrites on, channel SIMD width 4.
--
-- staticPlugin: emit a plugin to LINK into the host instead of a dylib (see
-- tzpl_StaticPlugin in the plugin ABI, and synthc/static.x).
fn compileToCpp(g SignalGraph, name String, applyRewrites Bool = true, simdWidth Int = 4,
                tags [String] = [String](), staticPlugin Bool = false) String {
	let ctx = g importGraph(name, applyRewrites, tags) analyzeForCodegen;
	if (ctx.errors length > 0) {
		var msg = "error: " $ name $ " analysis:";
		for (e : ctx.errors) { msg = msg $ "\n  " $ e; }
		return msg;
	}
	genCpp(ctx, name, simdWidth, staticPlugin)
}

-- Run-time voice counts
--
-- A voiced def can take its voice count when a node is made:
-- newNode(def, id, [voices]), with the count written in the graph as the
-- default. Voice state is then allocated per node, so memory follows the
-- count, and the count may exceed the one written.
--
-- The general body is compiled at two stand-in voice counts, and the two
-- results must be the same text: every use of the count is then a run-time
-- value. A graph that needs the number itself (it reshapes or indexes the
-- voicer's output, or does anything with it but reduce over the voices)
-- fails that check, as would a place in the code generator that still wrote
-- a literal. The stand-ins are multiples of 4 above 8 that are not powers of
-- two, so the code is the general four-voices-at-a-time form.

-- The general body, as a whole plugin (variant false) or as one body of a
-- plugin (variant true); with it, the count written in the graph.
fn _dynVoicesBody(g SignalGraph, name String, tags [String], staticPlugin Bool,
                  variant Bool, label String) Result<(VariantCode, Int), String> {
	let declared = declaredVoices(g importGraph(name, true, tags));
	if (declared == 0) { return Result<(VariantCode, Int), String>.err(label $ " has no voicer"); }
	var bodies [VariantCode] = [];
	for (standIn : [20, 28]) {
		var `scVoiceOverride Int = standIn;
		let ctx = g importGraph(name, true, tags) analyzeForCodegen;
		if (ctx.errors length > 0) {
			var msg = "error: " $ name $ " analysis:";
			for (e : ctx.errors) { msg = msg $ "\n  " $ e; }
			return Result<(VariantCode, Int), String>.err(msg);
		}
		if (variant) {
			bodies push!(genVariant(ctx, name, 4, declared));
		} else {
			var v = genVariant(ctx, name, 0, 0);    -- for the port facts only
			bodies push!(VariantCode { ...v, src: genCpp(ctx, name, 4, staticPlugin, false, declared) });
		}
	}
	if (bodies[0].src != bodies[1].src) {
		-- (SYNTHC_CORPUS_MODE=cppdyn20 / cppdyn28 print the two sources)
		return Result<(VariantCode, Int), String>.err(
			"%^: the voice count cannot be given per node here, because the graph uses the count as a number. "
			$ "Only reducing over the voices (sum) leaves the count open; reshaping or indexing the voicer's output fixes it."
			fmt(label));
	}
	Result<(VariantCode, Int), String>.ok((bodies[0], declared))
}

-- A plugin that is the general body alone: every count, the default
-- included, runs the same code. ok(source), or err with the reason.
fn compileDynVoicesToCpp(g SignalGraph, name String, tags [String] = [String](),
                         staticPlugin Bool = false) Result<String, String> {
	let r = _dynVoicesBody(g, name, tags, staticPlugin, false, name) try;
	Result<String, String>.ok(r.0.src)
}

-- The plugin defSynthVoices builds: the def exactly as defSynth compiles it,
-- for the default count, and the general body for every other count.
fn compileVoicesToCpp(g SignalGraph, name String, tags [String] = [String](),
                      staticPlugin Bool = false) Result<String, String> {
	let r = _dynVoicesBody(g, name $ "_g", tags, false, true, name) try;
	let ctx = g importGraph(name $ "_v0", true, tags) analyzeForCodegen;
	if (ctx.errors length > 0) {
		var msg = "error: " $ name $ " analysis:";
		for (e : ctx.errors) { msg = msg $ "\n  " $ e; }
		return Result<String, String>.err(msg);
	}
	Result<String, String>.ok(genVariantPlugin(name, staticPlugin, ["voices"], [[r.1]], 0,
	                                           [genVariant(ctx, name $ "_v0", 4)], [r.0]))
}

-- One stand-in's raw output: diff two to find what still depends on the
-- count (a debugging aid for the code generator).
fn _dumpStandIn(f GraphFn, name String, label String, standIn Int) Void {
	let g = makeGraph(f);
	let declared = declaredVoices(g importGraph(name, true, [String]()));
	if (declared == 0) { return; }
	var `scVoiceOverride Int = standIn;
	println("=== " $ label);
	println(genCpp(g importGraph(name, true, [String]()) analyzeForCodegen, name, 4, false, false, declared));
}

-- Print the analysis dump of each (name, graph function), for the golden
-- dump tests (integration-tests/run_synthc_dump_test.sh). With
-- SYNTHC_CORPUS_MODE=compile, compile and load each one instead and print
-- "COMPILE OK <name>" or "COMPILE FAIL <name>: <error>".
fn dumpCorpus(entries [(String, GraphFn)]) Void {
	let mode = match (getEnv("SYNTHC_CORPUS_MODE")) { some(m): m; none: ""; };
	let compile = mode == "compile";
	-- SYNTHC_VOICES=n: every voicer has n voices, whatever the graph says
	-- (for comparing a run-time count with the same count compiled in).
	var `scVoiceOverride Int = match (getEnv("SYNTHC_VOICES")) {
		some(v): match (parseInt(v)) { some(n): n; none: 0; };
		none: 0;
	};
	-- SYNTHC_ARGS=5,7: values for defs with instantiation arguments, by
	-- argument order. In mode "compile" each such def is built with those
	-- numbers written in (an ordinary def); in mode "compilesym" its general
	-- body is built with them as its defaults, so the two can be compared.
	var vals [Int] = [];
	match (getEnv("SYNTHC_ARGS")) {
		some(v): { for (part : v split(",")) { match (parseInt(part)) { some(k): { vals push!(k); } none: {} } } }
		none: {}
	}
	var `dimArgValues [Int] = vals;
	var `dimFixed Bool = !(vals isEmpty) && mode != "compilesym";
	for (e : entries) {
		if (mode == "compilesym") {
			let g = makeGraph(e.1);
			if (g.dimArgs isEmpty) { continue; }
			let cpp = compileToCpp(g, "corpus_" $ e.0);
			if (cpp startsWith("error:")) { println("COMPILE UNSUPPORTED %^: %^" fmt(e.0, cpp)); continue; }
			let err = writeCompileAndLoadAsync("corpus_" $ e.0, cpp) await;
			if (err length == 0) { println("COMPILE OK " $ e.0); }
			else { println("COMPILE FAIL " $ e.0 $ ": " $ err); }
			continue;
		}
		-- A def with instantiation arguments is analysed (the dump) but not
		-- yet compiled: the compiling modes pass over it.
		-- (The graph is built once: building draws the language's random
		-- numbers, and a second build would shift every later graph's.)
		if (mode == "cppdyn20" || mode == "cppdyn28") {
			_dumpStandIn(e.1, "corpus_" $ e.0, e.0, mode == "cppdyn20" ? 20 : 28);
		} else if (mode == "compiledyn") {
			-- voiced graphs as their general body alone (every count, the
			-- default included, runs it), compiled and loaded; a graph that
			-- cannot have a run-time voice count prints COMPILE FIXED
			let g = makeGraph(e.1);
			if (!(g.dimArgs isEmpty)) { println("SKIP %^: takes instantiation arguments" fmt(e.0)); continue; }
			match (compileDynVoicesToCpp(g, "corpus_" $ e.0)) {
				ok(cpp): {
					let err = writeCompileAndLoadAsync("corpus_" $ e.0, cpp) await;
					if (err length == 0) { println("COMPILE OK " $ e.0); }
					else { println("COMPILE FAIL " $ e.0 $ ": " $ err); }
				}
				err(msg): { println("COMPILE FIXED " $ e.0); }
			}
		} else if (mode == "cppdyn") {
			-- voiced graphs with a run-time voice count
			let g = makeGraph(e.1);
			if (!(g.dimArgs isEmpty)) { println("SKIP %^: takes instantiation arguments" fmt(e.0)); continue; }
			match (compileDynVoicesToCpp(g, "corpus_" $ e.0)) {
				ok(cpp): { println("=== " $ e.0); println(cpp); }
				err(msg): { println("=== " $ e.0); println("NOT DYNAMIC " $ msg); }
			}
		} else if (mode == "cpp") {
			-- the generated source, for before/after diffs of the code generator
			let g = makeGraph(e.1);
			if (!(g.dimArgs isEmpty)) { println("SKIP %^: takes instantiation arguments" fmt(e.0)); continue; }
			println("=== " $ e.0);
			println(compileToCpp(g, "corpus_" $ e.0));
		} else if (compile) {
			let g = makeGraph(e.1);
			if (!(g.dimArgs isEmpty)) { println("SKIP %^: takes instantiation arguments" fmt(e.0)); continue; }
			match (defSynthGraphChecked(g, "corpus_" $ e.0) await) {
				ok(_): println("COMPILE OK " $ e.0);
				err(msg): println("COMPILE FAIL " $ e.0 $ ": " $ msg);
			}
		} else {
			println(analysisDump(makeGraph(e.1), e.0));
		}
	}
}

-- The analysis dump of a graph (golden tests, debugging).
fn analysisDump(g SignalGraph, name String, applyRewrites Bool = true) String {
	let ctx = g importGraph(name, applyRewrites) analyze;
	var out = ctx dumpToString;
	for (e : ctx.errors) { out = out $ "ERROR " $ e $ "\n"; }
	out
}

-- Full pipeline: graph -> C++ -> dylib (written + compiled via clang). Returns
-- the dylib path on success or an error message.
fn compileGraph(g SignalGraph, name String) CompileResult {
	let cpp = compileToCpp(g, name);
	if (cpp startsWith("error:")) { return CompileResult.failed(cpp); }
	let path = writeAndCompileCpp(name, cpp);
	if (path startsWith("error:")) { return CompileResult.failed(path); }
	CompileResult.ok(path)
}

-- Compile, then load the resulting dylib into the engine and register the def.
fn compileAndLoadGraph(g SignalGraph, name String) String {
	match (compileGraph(g, name)) {
		failed(msg): msg;
		ok(path): loadSynthDylib(path);   -- "" on success, error otherwise
	}
}

-- Public entry point: builds the graph from a synth function, compiles it
-- with synthc, loads it, and reports. Returns the generated C++ source (handy
-- for inspection/testing).
--
-- Async: the graph analysis and C++ generation run here (fast), but the clang
-- compile + dylib load run on a worker thread so playing sequences keep
-- running. Await the returned future before the def's FIRST play; when
-- redefining a def that is already playing, fire-and-forget is fine. Nodes
-- already running the def keep their old code (the engine refcounts the
-- superseded def); only nodes created after the new build loads use it.
-- (Inside an NRT render the compile runs synchronously, so the future is
-- already resolved.)
--
-- A failed compile PANICS (prints the error and halts) -- a script must not
-- sail past a def that never loaded. Harnesses that need to tolerate and
-- report failures use defSynthChecked, which returns ok(cpp) / err(message)
-- instead of halting.
fn defSynth(synthFun GraphFn, synthName String) Future<String> =
	defSynth(synthFun, synthName, [String]());

async fn defSynth(synthFun GraphFn, synthName String, tags [String]) String {
	match (defSynthChecked(synthFun, synthName, tags) await) {
		ok(cpp): {
			if (cpp isEmpty) { println(synthName $ ": using the precompiled def."); }
			else { println(synthName $ " compiled successfully (synthc)."); }
			cpp
		}
		err(msg): { panic(msg); "" }
	}
}

-- defSynth with specialised bodies. For a def with instantiation arguments
-- (`arg` in the graph function), `sizes` lists argument tuples to build
-- as well as the general body: each is the same graph function compiled with
-- those numbers in place of the arguments, an ordinary def with every
-- optimisation. The plugin holds them beside the general body, and newNode
-- takes the one for its arguments if there is one:
--
--     lpfN defSynth("lpfN", [[1], [2]]) await;
--     newNode("lpfN", 100, [2]);     -- the body built for 2
--     newNode("lpfN", 101, [5]);     -- the general body
--
-- A def the general body does not compile yet is still built for the sizes
-- listed (and its defaults); other sizes are then refused when a node is made.
fn defSynth(synthFun GraphFn, synthName String, sizes [[Int]]) Future<String> =
	defSynth(synthFun, synthName, sizes, [String]());

async fn defSynth(synthFun GraphFn, synthName String, sizes [[Int]], tags [String]) String {
	match (defSynthChecked(synthFun, synthName, sizes, tags) await) {
		ok(cpp): {
			if (cpp isEmpty) { println(synthName $ ": using the precompiled def."); }
			else {
				println("%^ compiled successfully (synthc, %^ sizes)." fmt(synthName, sizes length));
				-- a def built for its listed sizes only says so in its first lines
				for (line : cpp split("\n")) { if (line startsWith("// note: ")) { println(line substring(9, line length - 9)); } }
			}
			cpp
		}
		err(msg): { panic(msg); "" }
	}
}

fn defSynthChecked(synthFun GraphFn, synthName String, sizes [[Int]]) Future<Result<String, String>> =
	defSynthChecked(synthFun, synthName, sizes, [String]());

async fn defSynthChecked(synthFun GraphFn, synthName String, sizes [[Int]], tags [String]) Result<String, String> {
	let allTags = mergeSynthTags(tags, defaultSynthTags());
	match (getEnv("TZPL_STATIC_PLUGIN_OUT")) {
		Option.some(dir): {
			let cpp = compileSizesToCpp(synthFun, synthName, sizes, allTags, true) try;
			let path = dir $ "/" $ synthName $ "_static.cpp";
			if (!writeFile(path, cpp)) {
				return Result<String, String>.err("exporting " $ synthName $ ": cannot write " $ path);
			}
			return Result<String, String>.ok(cpp);
		}
		Option.none: {}
	}
	if (!compilerAvailable()) {
		if (ae.hasSynthDef(synthName)) { return Result<String, String>.ok(""); }
		return Result<String, String>.err(
			"defSynth " $ synthName $ ": there is no C++ compiler on this platform and no "
			$ "precompiled def of that name. Patch one from precompiled defs with defGraph (graphdef.x).");
	}
	let cpp = compileSizesToCpp(synthFun, synthName, sizes, allTags, false) try;
	let err = writeCompileAndLoadAsync(synthName, cpp) await;
	if (err length > 0) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ err);
	}
	Result<String, String>.ok(cpp)
}

-- The plugin source of a def with instantiation arguments: its general body
-- and a specialised body for each tuple of `sizes`. ok(source), or err.
fn compileSizesToCpp(synthFun GraphFn, name String, sizes [[Int]], tags [String],
                     staticPlugin Bool) Result<String, String> {
	let g = makeGraph(synthFun);
	if (g.dimArgs isEmpty) {
		return Result<String, String>.err("%^: sizes were listed, but the def takes no arguments (arg)" fmt(name));
	}
	var argNames [String] = [];
	var defaults [Int] = [];
	for (a : g.dimArgs) { argNames push!(a.name); defaults push!(a.init); }
	var tuples [[Int]] = [];
	for (t : sizes) {
		if (t length != argNames length) {
			return Result<String, String>.err("%^: the sizes %^ give %^ arguments; the def takes %^ (%^)"
				fmt(name, t toString, t length, argNames length, argNames join(", ")));
		}
		for (x : t) {
			if (x < 1) { return Result<String, String>.err("%^: the sizes %^: an argument must be at least 1" fmt(name, t toString)); }
		}
		if (!(tuples contains(t))) { tuples push!(t); }
	}
	-- the general body
	let gname = name $ "_g";
	let gctx = g importGraph(gname, true, tags) analyzeForCodegen;
	var general [VariantCode] = [];
	var note = "";
	-- What the general body cannot do yet, in the analysis (a shape rule
	-- with no symbolic form) or in the code generator: the def is then its
	-- listed sizes and its defaults. (A real error of the graph fails those
	-- too, below.)
	var why [String] = [];
	if (gctx.errors length > 0) {
		why = gctx.errors;
	} else {
		let gv = genVariant(gctx, gname, 4);
		if (gv.src startsWith("error:")) { why = gv.src split("\n") drop(1) map(fn(l String) String { l trim }); }
		else { general push!(gv); }
	}
	if (general isEmpty) {
		note = "// note: %^ is built for the sizes listed only; other sizes are refused, because:\n" fmt(name);
		for (line : why) { note = note $ "// note:   " $ line $ "\n"; }
		if (!(tuples contains(defaults))) { tuples push!(defaults); }
	}
	var defaultIdx = NONE;
	var k = 0;
	while (k < tuples length) {
		if (tuples[k] == defaults) { defaultIdx = k; }
		k = k + 1;
	}
	-- the specialised bodies: the graph function run with the numbers written in
	var vs [VariantCode] = [];
	k = 0;
	while (k < tuples length) {
		let t = tuples[k];
		let vname = "%^_v%^" fmt(name, k);
		var `dimArgValues [Int] = t;
		var `dimFixed Bool = true;
		let ctx = makeGraph(synthFun) importGraph(vname, true, tags) analyzeForCodegen;
		if (ctx.errors length > 0) {
			var msg = "%^ at the sizes %^:" fmt(name, t toString);
			for (e : ctx.errors) { msg = msg $ "\n  " $ e; }
			return Result<String, String>.err(msg);
		}
		let v = genVariant(ctx, vname, 4);
		if (v.src startsWith("error:")) { return Result<String, String>.err("%^ at the sizes %^: %^" fmt(name, t toString, v.src)); }
		vs push!(v);
		k = k + 1;
	}
	-- Only shapes may differ between the bodies.
	let d = general isEmpty ? vs[defaultIdx] : general[0];
	k = 0;
	while (k < vs length) {
		let v = vs[k];
		if (v.sig != d.sig || v.hasBufs != d.hasBufs || v.hasBanks != d.hasBanks || v.voiced != d.voiced) {
			return Result<String, String>.err(
				"%^: at the sizes %^ the def's ports, buffers, sample banks or voicing differ in more than shape (a def's arguments may change port shapes only)"
				fmt(name, tuples[k] toString));
		}
		k = k + 1;
	}
	Result<String, String>.ok(note $ genVariantPlugin(name, staticPlugin, argNames, tuples, defaultIdx, vs, general, defaults))
}

-- defSynth with strict recurrences: every recurrence (filters, phasors,
-- envelopes) runs in its plain sample order instead of a block form, so the
-- synth matches its per-sample definition exactly rather than within
-- rounding. For reference renders; slower. TZPL_STRICT_RECURRENCES=1 does
-- the same for every compile.
fn defSynthStrict(synthFun GraphFn, synthName String) Future<String> =
	defSynthStrict(synthFun, synthName, [String]());

async fn defSynthStrict(synthFun GraphFn, synthName String, tags [String]) String {
	var `scStrictRecurrences Bool = true;
	defSynth(synthFun, synthName, tags) await
}

-- Fallible form of defSynth: ok(generated C++ source) on success,
-- err(message) on a failed analysis, compile, or load. Never halts and
-- prints nothing.
fn defSynthChecked(synthFun GraphFn, synthName String) Future<Result<String, String>> =
	defSynthChecked(synthFun, synthName, [String]());

async fn defSynthChecked(synthFun GraphFn, synthName String, tags [String]) Result<String, String> {
	let g = makeGraph(synthFun);
	defSynthGraphChecked(g, synthName, tags) await
}

-- The names from when defSynth was the retired C++ compiler's entry point
-- and synthc's was defSynthX; kept so existing scripts still run.
fn defSynthX(synthFun GraphFn, synthName String) Future<String> =
	defSynth(synthFun, synthName);
fn defSynthX(synthFun GraphFn, synthName String, tags [String]) Future<String> =
	defSynth(synthFun, synthName, tags);
fn defSynthXStrict(synthFun GraphFn, synthName String) Future<String> =
	defSynthStrict(synthFun, synthName);
fn defSynthXStrict(synthFun GraphFn, synthName String, tags [String]) Future<String> =
	defSynthStrict(synthFun, synthName, tags);
fn defSynthXChecked(synthFun GraphFn, synthName String) Future<Result<String, String>> =
	defSynthChecked(synthFun, synthName);
fn defSynthXChecked(synthFun GraphFn, synthName String, tags [String]) Future<Result<String, String>> =
	defSynthChecked(synthFun, synthName, tags);

-- Write a graph as a static plugin source, <dir>/<name>_static.cpp.
--
-- A voiced def is exported with a run-time voice count where it can have one
-- (compileVoicesToCpp): where the plugin is linked in there is no compiler
-- to make another count with. One that cannot is exported as written, and
-- takes fewer voices than that only (the engine's per-node limit).
fn exportStaticPlugin(g SignalGraph, synthName String, tags [String], dir String) Result<String, String> {
	var cpp = "";
	match (compileVoicesToCpp(g, synthName, tags, true)) {
		ok(src): { cpp = src; }
		err(_): { cpp = compileToCpp(g, synthName, true, 4, tags, true); }
	}
	if (cpp startsWith("error:")) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ cpp);
	}
	let path = dir $ "/" $ synthName $ "_static.cpp";
	if (!writeFile(path, cpp)) {
		return Result<String, String>.err("exporting " $ synthName $ ": cannot write " $ path);
	}
	Result<String, String>.ok(cpp)
}

-- Graph-level fallible entry: compile and load an already-built SignalGraph.
-- For callers (like live.proxy) that build the graph themselves in order to
-- scan it before compiling -- avoids running the graph function twice.
fn defSynthGraphChecked(g SignalGraph, synthName String) Future<Result<String, String>> =
	defSynthGraphChecked(g, synthName, [String]());

--
-- Two modes need no C++ compiler here:
--
--   Export (TZPL_STATIC_PLUGIN_OUT=<dir> in the environment): write the def
--   as a static plugin, <dir>/<name>_static.cpp, and register nothing. A
--   script that defines a library of defs is then, unchanged, the generator
--   for the plugins a host links in (CMake: TZPL_STATIC_PLUGINS_DIR).
--
--   No compiler (compilerAvailable() is false: iOS, the web): the def must
--   already be registered under this name -- a static plugin. It is matched
--   by NAME only; the graph is not compared with the one that was shipped.
--   Resolves to ok("") (there is no generated source).
async fn defSynthGraphChecked(g SignalGraph, synthName String, tags [String]) Result<String, String> {
	let allTags = mergeSynthTags(tags, defaultSynthTags());
	match (getEnv("TZPL_STATIC_PLUGIN_OUT")) {
		Option.some(dir): { return exportStaticPlugin(g, synthName, allTags, dir); }
		Option.none: {}
	}
	if (!compilerAvailable()) {
		if (ae.hasSynthDef(synthName)) { return Result<String, String>.ok(""); }
		return Result<String, String>.err(
			"defSynth " $ synthName $ ": there is no C++ compiler on this platform and no "
			$ "precompiled def of that name. Patch one from precompiled defs with defGraph (graphdef.x).");
	}
	let cpp = compileToCpp(g, synthName, true, 4, allTags);
	if (cpp startsWith("error:")) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ cpp);
	}
	let err = writeCompileAndLoadAsync(synthName, cpp) await;
	if (err length > 0) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ err);
	}
	Result<String, String>.ok(cpp)
}


---------------------------------------------------------------------------
-- Defs with instantiation arguments
--
-- A def may take integer arguments when a node is made: a channel count, a
-- voice count. The graph function receives them as plain Ints, so it uses
-- them wherever a dimension goes:
--
--     defSynthArgs(fn(a [Int]) S {
--         inlet("in", a[0] chansShape) lpf(control("freq", 20.0, 20000.0, 1000.0)) outlet("out")
--     }, "lpfN", [("chans", 2)], [[1], [2], [4], [8]]) await;
--
--     newNode("lpfN", 100);          -- the default: 2 channels
--     newNode("lpfN", 101, [8]);     -- 8 channels
--
-- `args` names each argument and gives its default. `variants` lists the
-- argument tuples the def is built for (the defaults are added if absent).
-- Each one is compiled as an ordinary def with those numbers written in, so
-- it gets every optimisation; the plugin holds them all and newNode picks.
-- Arguments outside the list are refused (tzpl_errNotImplemented).
--
-- Only port SHAPES may depend on the arguments: every variant must have the
-- same ports, by name, element type and spec, and the same buffers.
--
-- The modes are defSynth's: compile and load; export a static plugin
-- (TZPL_STATIC_PLUGIN_OUT); or, with no compiler, resolve a precompiled def
-- by name.

type GraphArgsFn = fn([Int]) S;

-- The plugin source, or err.
fn compileVariantsToCpp(synthFun GraphArgsFn, name String, args [(String, Int)],
                        variants [[Int]], tags [String], staticPlugin Bool) Result<String, String> {
	if (args isEmpty) { return Result<String, String>.err(name $ ": a def with arguments needs at least one"); }
	var argNames [String] = [];
	var defaults [Int] = [];
	for (a : args) { argNames push!(a.0); defaults push!(a.1); }
	var tuples [[Int]] = [];
	for (t : variants) {
		if (t length != args length) {
			return Result<String, String>.err("%^: variant %^ has %^ arguments; the def takes %^"
				fmt(name, t toString, t length, args length));
		}
		for (x : t) {
			if (x < 1) { return Result<String, String>.err("%^: variant %^: an argument must be at least 1" fmt(name, t toString)); }
		}
		if (!(tuples contains(t))) { tuples push!(t); }
	}
	if (!(tuples contains(defaults))) { tuples push!(defaults); }
	var defaultIdx = 0;
	var k = 0;
	while (k < tuples length) {
		if (tuples[k] == defaults) { defaultIdx = k; }
		k = k + 1;
	}

	var vs [VariantCode] = [];
	k = 0;
	while (k < tuples length) {
		let t = tuples[k];
		let vname = "%^_v%^" fmt(name, k);
		let g = makeGraph(fn() S { synthFun(t) });
		let ctx = g importGraph(vname, true, tags) analyzeForCodegen;
		if (ctx.errors length > 0) {
			var msg = "%^%^ analysis:" fmt(name, t toString);
			for (e : ctx.errors) { msg = msg $ "\n  " $ e; }
			return Result<String, String>.err(msg);
		}
		vs push!(genVariant(ctx, vname, 4));
		k = k + 1;
	}
	-- Only shapes may differ.
	let d = vs[defaultIdx];
	k = 0;
	while (k < vs length) {
		let v = vs[k];
		if (v.sig != d.sig) {
			return Result<String, String>.err(
				"%^: the ports of %^%^ differ from those of %^%^ in more than shape (a def's arguments may change port shapes only)"
				fmt(name, name, tuples[k] toString, name, defaults toString));
		}
		if (v.hasBufs != d.hasBufs || v.hasBanks != d.hasBanks || v.voiced != d.voiced) {
			return Result<String, String>.err(
				"%^: %^%^ and %^%^ differ in buffers, sample banks or voicing"
				fmt(name, name, tuples[k] toString, name, defaults toString));
		}
		k = k + 1;
	}
	Result<String, String>.ok(genVariantPlugin(name, staticPlugin, argNames, tuples, defaultIdx, vs))
}

fn defSynthArgsChecked(synthFun GraphArgsFn, synthName String, args [(String, Int)],
                       variants [[Int]]) Future<Result<String, String>> =
	defSynthArgsChecked(synthFun, synthName, args, variants, [String]());

async fn defSynthArgsChecked(synthFun GraphArgsFn, synthName String, args [(String, Int)],
                             variants [[Int]], tags [String]) Result<String, String> {
	let allTags = mergeSynthTags(tags, defaultSynthTags());
	match (getEnv("TZPL_STATIC_PLUGIN_OUT")) {
		Option.some(dir): {
			let cpp = compileVariantsToCpp(synthFun, synthName, args, variants, allTags, true) try;
			let path = dir $ "/" $ synthName $ "_static.cpp";
			if (!writeFile(path, cpp)) {
				return Result<String, String>.err("exporting " $ synthName $ ": cannot write " $ path);
			}
			return Result<String, String>.ok(cpp);
		}
		Option.none: {}
	}
	if (!compilerAvailable()) {
		if (ae.hasSynthDef(synthName)) { return Result<String, String>.ok(""); }
		return Result<String, String>.err(
			"defSynthArgs " $ synthName $ ": there is no C++ compiler on this platform and no "
			$ "precompiled def of that name.");
	}
	let cpp = compileVariantsToCpp(synthFun, synthName, args, variants, allTags, false) try;
	let err = writeCompileAndLoadAsync(synthName, cpp) await;
	if (err length > 0) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ err);
	}
	Result<String, String>.ok(cpp)
}

-- As defSynth: panics on failure, resolves to the generated source.
fn defSynthArgs(synthFun GraphArgsFn, synthName String, args [(String, Int)],
                variants [[Int]]) Future<String> =
	defSynthArgs(synthFun, synthName, args, variants, [String]());

async fn defSynthArgs(synthFun GraphArgsFn, synthName String, args [(String, Int)],
                      variants [[Int]], tags [String]) String {
	match (defSynthArgsChecked(synthFun, synthName, args, variants, tags) await) {
		ok(cpp): {
			if (cpp isEmpty) { println(synthName $ ": using the precompiled def."); }
			else { println("%^ compiled successfully (synthc, %^ variants)." fmt(synthName, variants length)); }
			cpp
		}
		err(msg): { panic(msg); "" }
	}
}


---------------------------------------------------------------------------
-- defSynthVoices: a voiced def whose voice count is given per node.
--
--     ksPluck() defSynthVoices("ksPluck") await;
--     newNode("ksPluck", 100);            -- the count in the graph
--     newNode("ksPluck", 101, [64]);      -- 64 voices, allocated for this node
--     newNode("ksPluck", 102, ["voices": 3]);
--
-- With defSynth the count in the graph is the most a node can have, and
-- every node holds state for all of them. Here a node made with the default
-- count runs exactly the code defSynth makes; any other count runs a general
-- body, four voices at a time, with its state allocated for that count.
--
-- Fails for a graph that uses the count as a number: anything done with the
-- voicer's output other than reducing over the voices (`sum`).
--
-- A static plugin export (TZPL_STATIC_PLUGIN_OUT) does this for every voiced
-- def that allows it, defSynth included.

fn defSynthVoicesChecked(synthFun GraphFn, synthName String) Future<Result<String, String>> =
	defSynthVoicesChecked(synthFun, synthName, [String]());

async fn defSynthVoicesChecked(synthFun GraphFn, synthName String, tags [String]) Result<String, String> {
	let g = makeGraph(synthFun);
	let allTags = mergeSynthTags(tags, defaultSynthTags());
	match (getEnv("TZPL_STATIC_PLUGIN_OUT")) {
		Option.some(dir): { return exportStaticPlugin(g, synthName, allTags, dir); }
		Option.none: {}
	}
	if (!compilerAvailable()) {
		if (ae.hasSynthDef(synthName)) { return Result<String, String>.ok(""); }
		return Result<String, String>.err(
			"defSynthVoices " $ synthName $ ": there is no C++ compiler on this platform and no "
			$ "precompiled def of that name.");
	}
	let cpp = compileVoicesToCpp(g, synthName, allTags, false) try;
	let err = writeCompileAndLoadAsync(synthName, cpp) await;
	if (err length > 0) {
		return Result<String, String>.err("compiling " $ synthName $ " (synthc) failed: " $ err);
	}
	Result<String, String>.ok(cpp)
}

fn defSynthVoices(synthFun GraphFn, synthName String) Future<String> =
	defSynthVoices(synthFun, synthName, [String]());

async fn defSynthVoices(synthFun GraphFn, synthName String, tags [String]) String {
	match (defSynthVoicesChecked(synthFun, synthName, tags) await) {
		ok(cpp): {
			if (cpp isEmpty) { println(synthName $ ": using the precompiled def."); }
			else { println(synthName $ " compiled successfully (synthc, run-time voices)."); }
			cpp
		}
		err(msg): { panic(msg); "" }
	}
}
