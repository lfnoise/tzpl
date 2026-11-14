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

-- Print the analysis dump of each (name, graph function), for the golden
-- dump tests (integration-tests/run_synthc_dump_test.sh). With
-- SYNTHC_CORPUS_MODE=compile, compile and load each one instead and print
-- "COMPILE OK <name>" or "COMPILE FAIL <name>: <error>".
fn dumpCorpus(entries [(String, GraphFn)]) Void {
	let compile = match (getEnv("SYNTHC_CORPUS_MODE")) { some(m): m == "compile"; none: false; };
	for (e : entries) {
		if (compile) {
			match (defSynthChecked(e.1, "corpus_" $ e.0) await) {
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
fn exportStaticPlugin(g SignalGraph, synthName String, tags [String], dir String) Result<String, String> {
	let cpp = compileToCpp(g, synthName, true, 4, tags, true);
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
