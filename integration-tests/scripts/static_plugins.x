-- Static plugins: defs linked into the app, for platforms with no C++
-- compiler. One script, run three ways by static_plugins_e2e.sh:
--
--   export     TZPL_STATIC_PLUGIN_OUT=<dir>, on a normal build: every defSynth
--              below writes <dir>/<name>_static.cpp and registers nothing.
--   reference  --nrt on the normal build: the defs compile to dylibs.
--   static     --nrt on a build configured with TZPL_STATIC_PLUGINS_DIR=<dir>
--              and TZPL_NO_COMPILER: the same defSynth lines resolve to the
--              linked-in defs.
--
-- The two renders must be sample-identical: sinosc -> fxEcho -> fxFilter,
-- plus a DC from a def that reads a shared-input slot (the pointer a static
-- plugin has the host aim at the engine's table), plus another from a def
-- with an instantiation argument (several variants in one plugin, which
-- share that pointer), plus two defs whose size is a symbolic argument
-- (`arg`): one that is its general body alone, and one with bodies for 1 and
-- 2 channels beside it.
import synthdef.*;
import synthc.compile.*;
import std.result.*;
import common_ugens.*;
import effects.*;
import instruments.*;
import audio_engine.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

fn spShared() S { sharedIn(5) * 0.5 |> outlet }

fxEcho defSynth("fxEcho", ["fx"]) await;
fxFilter defSynth("fxFilter", ["fx"]) await;
spShared defSynth("spShared") await;
ksPluck() defSynth("ksPluck", ["note"]) await;
-- one def, two widths
defSynthArgs(fn(a [Int]) S { sharedIn(5) * control("gain", lspec(0.0, 4.0, 1.0), a[0]) |> outlet },
             "spGainN", [("chans", 2)], [[1], [2]]) await;

-- sizes as symbolic arguments: the general body, and with bodies for 1 and 2
fn spGainSym() S { sharedIn(5) * control("gain", lspec(0.0, 4.0, 1.0), arg("chans", 2)) |> outlet }
spGainSym defSynth("spGainG") await;
spGainSym defSynth("spGainD", [[1], [2]]) await;

let exporting = getEnv("TZPL_STATIC_PLUGIN_OUT") isSome;

if (!exporting) {
    check("the defs are registered", hasSynthDef("fxEcho") && hasSynthDef("fxFilter")
          && hasSynthDef("spShared") && hasSynthDef("ksPluck"));
    check("ksPluck is voiced (a notes input)", defInputs("ksPluck") map(fn(p DefPort) String { p.name }) contains("notes"));
    check("spGainN takes chans and has both widths",
          defArgs("spGainN") length == 1 && defArgs("spGainN")[0].name == "chans"
          && defOutputs("spGainN")[0].shape == [2] && defOutputs("spGainN", [1])[0].shape isEmpty
          && defOutputs("spGainN", [3]) isEmpty);
    check("spGainG and spGainD take chans at any size",
          defArgs("spGainG") length == 1 && defArgs("spGainD")[0].name == "chans"
          && defOutputs("spGainG", [7])[0].shape == [7] && defOutputs("spGainD", [5])[0].shape == [5]
          && defOutputs("spGainD", [1])[0].shape == [1]);
    check("fxEcho has its controls", defInputs("fxEcho") map(fn(p DefPort) String { p.name }) contains("feedback"));

    if (!compilerAvailable()) {
        -- A shipped voiced def was exported with a run-time voice count: it
        -- takes more voices than its graph declares (8).
        let np = defInputs("ksPluck", [64]) filter(fn(p DefPort) Bool { p.name == "notes" });
        check("a shipped voiced def takes any voice count", np length == 1 && np[0].shape[0] == 64);
        -- A def that was not shipped cannot be made here; the error says so.
        match (fxTremolo defSynthChecked("notShipped") await) {
            ok(cpp): check("an unshipped def is refused without a compiler", false);
            err(msg): { check("an unshipped def is refused without a compiler", true); println(msg); }
        }
    }

    safetyLimiter(false);
    setSharedInput(5, 0.25);
    begin();
    newNode("sinosc", 100);
    setInput(100, 0, 330.0);
    setInput(100, 1, 0.2);
    newNode("fxEcho", 101);
    setInput(101, "time", 0.05);
    newNode("fxFilter", 102);
    connect(100, 0, 101, 0);
    connect(101, 0, 102, 0);
    connect(102, 0, 0, 0);
    newNode("spShared", 103);
    connect(103, 0, 0, 0);
    -- 3 voices: the compiled-in limit on the dylib build, the general body
    -- on the static one (silent either way: no notes)
    newNode("ksPluck", 105, [3]);
    connect(105, 0, 0, 0);
    newNode("spGainN", 104, [1]);
    setInput(104, "gain", 0.2);
    connect(104, 0, 0, 0);
    -- 3 channels of the general-only def (0.005 each), 2 of spGainD (its
    -- body for 2; 0.025 each) and 5 of it (the general body; 0.01 each)
    newNode("spGainG", 106, [3]);
    setInput(106, "gain", 0.02);
    connect(106, 0, 0, 0);
    newNode("spGainD", 107);
    setInput(107, "gain", 0.1);
    connect(107, 0, 0, 0);
    newNode("spGainD", 108, [5]);
    setInput(108, "gain", 0.04);
    connect(108, 0, 0, 0);
    check("the bundle is accepted", sched(0) == 0);
}
