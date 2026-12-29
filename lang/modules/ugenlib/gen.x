-- ugenlib/gen.x
-- The ugen library's generator: wraps each manifest entry in a graph
-- function and defines it as u_<name>, with a `chans` argument (default 1)
-- and specialised bodies for 1 and 2 channels.
--
-- Library names are reserved (audio_engine's reservedDefNameError), so this
-- runs with TZPL_UGENLIB_GEN=1 in the environment. Like any defSynth, it
-- compiles and loads each def, or with TZPL_STATIC_PLUGIN_OUT=<dir> writes
-- <dir>/u_<name>_static.cpp for a build to link in.

import synthdef.*;
import synthc.compile.*;
import audio_engine as ae;
import ugenlib.entry.*;
import ugenlib.manifest.*;
import ugenlib.ugens.*;

-- The channel counts each def gets a specialised body for; others use the
-- general body.
let libSizes = [[1], [2]];

fn libDefName(e UEntry) String = ae.libraryDefPrefix $ e.name;
fn libDefName(w UWhole) String = ae.libraryDefPrefix $ w.name;

-- The graph function of an entry: its ports, `chans` channels wide, fed to
-- its body, whose results are its outlets.
fn entryGraphFn(e UEntry) GraphFn = fn() S {
    let n = arg("chans", 1);
    var ins [S] = [];
    for (p : e.ins) {
        match (p.spec) {
            Option.some(sp): { ins push!(p.initOnly ? initControl(p.name, sp, n) : control(p.name, sp, n)); }
            Option.none: { ins push!(inlet(FLOAT32, n, p.name)); }
        }
    }
    let outs = e.body(ins);
    var last = outs[0];
    var i = 0;
    while (i < outs length) {
        last = outs[i] outlet(e.outs[i]);
        i = i + 1;
    }
    last
};

-- Define every entry. Prints one line per def; returns the failures.
async fn defineLibrary(entries [UEntry]) [String] {
    var failed [String] = [];
    for (e : entries) {
        let name = e libDefName;
        match (defSynthChecked(e entryGraphFn, name, libSizes) await) {
            ok(_): { println("UGENLIB OK " $ name); }
            err(msg): {
                println("UGENLIB FAIL " $ name $ ": " $ msg);
                failed push!(name);
            }
        }
    }
    failed
}

-- Define every whole def, as it is. Prints one line per def; returns the
-- failures.
async fn defineWholes(wholes [UWhole]) [String] {
    var failed [String] = [];
    for (w : wholes) {
        let name = w libDefName;
        match (defSynthChecked(w.graph, name, w.tags) await) {
            ok(_): { println("UGENLIB OK " $ name); }
            err(msg): {
                println("UGENLIB FAIL " $ name $ ": " $ msg);
                failed push!(name);
            }
        }
    }
    failed
}

-- The whole library: every entry, then every whole def.
async fn defineLibrary() [String] {
    var failed = defineLibrary(libraryEntries()) await;
    failed append!(defineWholes(wholeEntries()) await);
    failed
}
