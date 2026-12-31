// Tzopilotl
// Copyright (C) 2026 James McCartney
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
//  tzpl_audio_engine_ffi.cpp
//  bridge
//
//  FFI bridge: wraps engine client functions into the CFun signature
//  expected by the Tzopilotl VM, and registers them with the compiler.
//

#include "tzpl_audio_engine_ffi.hpp"
#include <cstring>
#include "tzpl_app_context.hpp"
#include "tzpl_ui_state.hpp"
#include "tzpl_nrt_render.hpp"
#include "tzpl.hpp"
#include "value.hpp"
#include "tzpl_client_interface.hpp"
#include "tzpl_shape.hpp"
#include "tzpl_engine.hpp"
#include "tzpl_builtin_defs.hpp"
#include "tzpl_sample_bank.hpp"
#include "tzpl_vm_commands.hpp"
#include "nrt_vm.hpp"
#include "module_compiler.hpp"
#include "incremental_compiler.hpp"
#include "diagnostic.hpp"
#include <thread>
#include <chrono>
#include <string>
#include <utility>
#include <cmath>
#include <fstream>
#include <sstream>
#include <format>

// Both tzpl and engine define i64/f64/etc. in different ways.
// engine: namespace engine { using i64 = long; }
// tzpl:        using i64 = int64_t;  (which is long long on macOS)
// We use explicit namespace qualification and casts where needed.

namespace bridge {

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Retrieve the AppContext stored in the VM's userData.
static AppContext* getAppContext(ts::VM& vm) {
    return static_cast<AppContext*>(vm.userData());
}

// Retrieve the Engine* to target. If a render context is active on this
// thread (we're inside a render's setup closure or one of its scheduled
// handlers), commands route to the render's engine. Otherwise they target
// the live engine via the AppContext.
static engine::Engine* getEngine(ts::VM& vm) {
    if (auto* r = bridge::currentRenderContext()) {
        return r->engine;
    }
    auto* ctx = getAppContext(vm);
    return ctx ? ctx->engine : nullptr;
}

// Map a tzpl_SErr to its enumerator name for diagnostic output.
static char const* errName(tzpl_SErr err) {
    switch (err) {
        case tzpl_errNone:                   return "errNone";
        case tzpl_errInternal:               return "errInternal";
        case tzpl_errNodeIDAlreadyTaken:     return "errNodeIDAlreadyTaken";
        case tzpl_errNodeDefNotFound:        return "errNodeDefNotFound";
        case tzpl_errNodeNotFound:           return "errNodeNotFound";
        case tzpl_errNoteNotFound:           return "errNoteNotFound";
        case tzpl_errControlNotFound:        return "errControlNotFound";
        case tzpl_errDeviceNotFound:         return "errDeviceNotFound";
        case tzpl_errAlreadyAdded:           return "errAlreadyAdded";
        case tzpl_errAlreadyRemoved:         return "errAlreadyRemoved";
        case tzpl_errSiloOutOfRange:         return "errSiloOutOfRange";
        case tzpl_errInputOutOfRange:        return "errInputOutOfRange";
        case tzpl_errOutputOutOfRange:       return "errOutputOutOfRange";
        case tzpl_errNoAudioDevices:         return "errNoAudioDevices";
        case tzpl_errAudioNotInitialized:    return "errAudioNotInitialized";
        case tzpl_errCommandsQueuedButNotSent: return "errCommandsQueuedButNotSent";
        case tzpl_errNoActiveBundle:         return "errNoActiveBundle";
        case tzpl_errEngineInUse:            return "errEngineInUse";
        case tzpl_errCyclicConnection:       return "errCyclicConnection";
        case tzpl_errTypeMismatch:           return "errTypeMismatch";
        case tzpl_errRateMismatch:           return "errRateMismatch";
        case tzpl_errChanMismatch:           return "errChanMismatch";
        case tzpl_errNumPortsMismatch:       return "errNumPortsMismatch";
        case tzpl_errNotImplemented:         return "errNotImplemented";
        case tzpl_errTooLate:                return "errTooLate";
        case tzpl_errClockOutOfRange:        return "errClockOutOfRange";
        case tzpl_errResourceLimit:          return "errResourceLimit";
        case tzpl_errBadSampleBank:          return "errBadSampleBank";
        case tzpl_errRegionOutOfRange:       return "errRegionOutOfRange";
        case tzpl_errInitOnlyInput:          return "errInitOnlyInput";
    }
    return "errUnknown";
}

// Strip the "ffi_" prefix compilers add to __func__ so the log message
// matches the name callers see in Tzopilotl.
static char const* stripFfiPrefix(char const* name) {
    if (name && name[0] == 'f' && name[1] == 'f' && name[2] == 'i' && name[3] == '_') {
        return name + 4;
    }
    return name;
}

// Convert a tzpl_SErr to an Int return value (0 = success). If the engine
// returned an error, log it to stderr so the failure is not silent.
static void returnErr(ts::VM& vm, u16 dst, tzpl_SErr err, char const* fnName) {
    if (err != tzpl_errNone) {
        std::fprintf(vm.errorOutput(), "audio_engine.%s: %s\n",
                     stripFfiPrefix(fnName), errName(err));
    }
    vm.reg(dst).i = static_cast<i64>(err);
}

// Extract a C string from a Tzopilotl String object in a register.
static const char* regString(ts::VM& vm, u16 reg) {
    return ts::stringData(vm.reg(reg).o);
}

// Unbind ui widgets whose engine fast path targets `nodeID` (all nodes if
// nodeID < 0). Freeing a node otherwise leaves its widgets sending
// setInput at a dead ID, spamming errNodeNotFound on every drag; unbound
// widgets are silent until code rebinds them.
static void unbindWidgetsForNode(AppContext* ctx, std::int64_t nodeID) {
    if (!ctx || !ctx->uiState) return;
    std::lock_guard<std::mutex> lock(ctx->uiState->mtx);
    for (auto& w : ctx->uiState->widgets) {
        if (w->target && (nodeID < 0 || w->target->nodeID == (long)nodeID))
            w->target.reset();
        if (w->target2 && (nodeID < 0 || w->target2->nodeID == (long)nodeID))
            w->target2.reset();
    }
}


// ---------------------------------------------------------------------------
// Engine lifecycle
// ---------------------------------------------------------------------------

// fn engineStart() -> Void
static void ffi_engineStart(ts::VM& vm, u16 dst, u16, u16) {
    engine::startAudio(getEngine(vm));
}

// fn engineStop() -> Void
static void ffi_engineStop(ts::VM& vm, u16 dst, u16, u16) {
    if (bridge::currentRenderContext()) {
        bridge::requestEndCurrentRender();
        return;
    }
    engine::stopAudio(getEngine(vm));
}

// fn isAudioRunning() -> Bool
static void ffi_isAudioRunning(ts::VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = engine::isAudioRunning(getEngine(vm)) ? 1 : 0;
}

// fn getStreamTime() -> Float
static void ffi_getStreamTime(ts::VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).f = engine::getStreamTime(getEngine(vm));
}

// fn masterGain(gain: Float) -> Void
static void ffi_masterGain(ts::VM& vm, u16 dst, u16, u16 argBase) {
    f32 gain = static_cast<f32>(vm.reg(argBase).f);
    engine::masterGain(getEngine(vm), gain);
}

// fn safetyLimiter(on: Bool) -> Void
static void ffi_safetyLimiter(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Enable en = vm.reg(argBase).i ? engine::kOn : engine::kOff;
    engine::safetyLimiter(getEngine(vm), en);
}

// fn setFeedbackMode(silo: Int, mode: Int) -> Void
// How the silo runs a cycle of connections (engine::FeedbackMode ordinal).
static void ffi_setFeedbackMode(ts::VM& vm, u16, u16, u16 argBase) {
    engine::feedbackMode(getEngine(vm), static_cast<int>(vm.reg(argBase).i),
                         static_cast<engine::FeedbackMode>(vm.reg(argBase + 1).i));
}

// fn inputChannels() -> Int
// Returns the number of hardware input channels (0 if input is disabled).
static void ffi_inputChannels(ts::VM& vm, u16 dst, u16, u16) {
    engine::Engine* eng = getEngine(vm);
    // Access streamParams_ directly -- it's set at init time, safe to read.
    vm.reg(dst).i = eng ? eng->streamParams_.inputChannels : 0;
}

// fn panicSchedulers() -> Int
// The scripting/REPL equivalent of the app's "clear schedulers" panic button:
// clear the NRT tempo scheduler, every silo's pending beat-scheduled bundles,
// and every silo's tasks AND delay-driven actors. Returns the NRT scheduler's
// dropped-handler count. Awaitable top-level delays are kept (see clearAll).
static void ffi_panicSchedulers(ts::VM& vm, u16 dst, u16, u16) {
    auto* ctx = getAppContext(vm);
    vm.reg(dst).i = ctx ? bridge::panicClearSchedulers(*ctx) : 0;
}

// fn wireDef(chans Int) -> String
// fn gainDef(chans Int) -> String
// Name of the engine's native N-channel pass-through / gain def, registering
// it on the current engine (live or per-render) if this is the first use of
// that width. No plugin compile is involved; the name is usable in newNode
// as soon as the call returns. Empty string when there is no engine or chans
// is out of range.
static void ffi_wireDef(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    auto chans = vm.reg(argBase).i;
    char const* name = (eng && chans >= 1 && chans <= 1024)
        ? engine::ensureWireDef(eng, (int)chans) : "";
    vm.reg(dst).o = new ts::StringObj(name);
}

// fn wireDef(shape [Int]) -> String     (dims in use, row-major: [2, 3] = 2x3;
// fn gainDef(shape [Int]) -> String      the rank is their count, [] a scalar)
static bool regShape(ts::VM& vm, u16 r, tzpl_Shape& out) {
    auto* arr = vm.reg(r).o;
    usize n = ts::arraySize(arr);
    if (n > TZPL_MAX_RANK) return false;
    out = tzpl_Shape{{1, 1, 1, 1}, (u32)n};
    i64 total = 1;
    for (usize i = 0; i < n; ++i) {
        i64 d = ts::arrayGetInt(arr, i);
        if (d < 1) return false;
        total *= d;
        out.dims[TZPL_MAX_RANK - n + i] = (u32)d;
    }
    return total <= 1024;
}

static void ffi_wireDefShape(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    tzpl_Shape shape;
    char const* name = (eng && regShape(vm, argBase, shape)) ? engine::ensureWireDef(eng, shape) : "";
    vm.reg(dst).o = new ts::StringObj(name);
}

static void ffi_gainDefShape(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    tzpl_Shape shape;
    char const* name = (eng && regShape(vm, argBase, shape)) ? engine::ensureGainDef(eng, shape) : "";
    vm.reg(dst).o = new ts::StringObj(name);
}

static void ffi_gainDef(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    auto chans = vm.reg(argBase).i;
    char const* name = (eng && chans >= 1 && chans <= 1024)
        ? engine::ensureGainDef(eng, (int)chans) : "";
    vm.reg(dst).o = new ts::StringObj(name);
}

// ---------------------------------------------------------------------------
// Plugin loading
// ---------------------------------------------------------------------------

// fn loadPlugins(path: String) -> Bool
static void ffi_loadPlugins(ts::VM& vm, u16 dst, u16, u16 argBase) {
    bool ok = engine::loadDefs(getEngine(vm), regString(vm, argBase));
    vm.reg(dst).i = ok ? 1 : 0;
}

// fn loadPlugin(path: String, name: String) -> Bool
static void ffi_loadPlugin(ts::VM& vm, u16 dst, u16, u16 argBase) {
    const char* path = regString(vm, argBase);
    const char* name = regString(vm, argBase + 1);
    bool ok = engine::loadDef(getEngine(vm), path, name);
    vm.reg(dst).i = ok ? 1 : 0;
}

// ---------------------------------------------------------------------------
// Command bundling
// ---------------------------------------------------------------------------

// fn begin() -> Int   (returns error code, 0 = success)
// The target silo is chosen at submit time: go(silo) / sched(silo, ...).
static void ffi_begin(ts::VM& vm, u16 dst, u16, u16) {
    returnErr(vm, dst, engine::begin(getEngine(vm)), __func__);
}

// fn go(silo: Int) -> Int  (send bundle to silo for immediate execution)
static void ffi_sched_immediate(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int silo = static_cast<int>(vm.reg(argBase).i);
    returnErr(vm, dst, engine::go(silo), __func__);
}

// fn sched(silo: Int, clock: Int, beat: Float) -> Int
static void ffi_sched(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int silo = static_cast<int>(vm.reg(argBase).i);
    int clock = static_cast<int>(vm.reg(argBase + 1).i);
    f64 beat = vm.reg(argBase + 2).f;
    returnErr(vm, dst, engine::sched(silo, clock, beat), __func__);
}

// fn schedPolicy(silo: Int, clock: Int, beat: Float, policy: Int) -> Int
static void ffi_schedPolicy(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int silo = static_cast<int>(vm.reg(argBase).i);
    int clock = static_cast<int>(vm.reg(argBase + 1).i);
    f64 beat = vm.reg(argBase + 2).f;
    auto policy = static_cast<engine::SchedPolicy>(vm.reg(argBase + 3).i);
    returnErr(vm, dst, engine::sched(silo, clock, beat, policy), __func__);
}

// fn setTempo(clock: Int, bpm: Float) -> Int
static void ffi_setTempo(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int clock = static_cast<int>(vm.reg(argBase).i);
    f64 bpm = vm.reg(argBase + 1).f;
    returnErr(vm, dst, engine::setTempo(getEngine(vm), clock, bpm), __func__);
}

// fn schedTempoChange(clock: Int, atBeat: Float, targetBPM: Float, rampBeats: Float) -> Int
static void ffi_schedTempoChange(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int clock = static_cast<int>(vm.reg(argBase).i);
    f64 atBeat = vm.reg(argBase + 1).f;
    f64 targetBPM = vm.reg(argBase + 2).f;
    f64 rampBeats = vm.reg(argBase + 3).f;
    returnErr(vm, dst,
        engine::schedTempoChange(getEngine(vm), clock, atBeat, targetBPM, rampBeats),
        __func__);
}

// fn clockBeats(clock: Int) -> Float
static void ffi_clockBeats(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int clock = static_cast<int>(vm.reg(argBase).i);
    vm.reg(dst).f = engine::clockBeats(getEngine(vm), clock);
}

// fn clockTempo(clock: Int) -> Float  (BPM)
static void ffi_clockTempo(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int clock = static_cast<int>(vm.reg(argBase).i);
    vm.reg(dst).f = engine::clockTempoBPM(getEngine(vm), clock);
}

// ---------------------------------------------------------------------------
// Node operations
// ---------------------------------------------------------------------------

// fn newNode(defName: String, nodeID: Int) -> Int
// fn newNode(defName: String, nodeID: Int, args: [Int]) -> Int
//   args: instantiation arguments (engine::newNode), by position.
// fn newNodeValues(defName, nodeID, args: [Int], names: [String],
//                  counts: [Int], values: [Float]) -> Int
//   with initial input values: input names[k] starts at the next counts[k]
//   of `values` (audio_engine.x's newNode overloads take a map).
static void newNodeImpl(ts::VM& vm, u16 dst, u16 argBase, bool hasArgs, bool hasValues = false) {
    const char* defName = regString(vm, argBase);
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    // The bundle is validated at submit, where the failure surfaces as a bare
    // "sched_immediate: errNodeDefNotFound" with no def name. Name it here,
    // with the usual cause -- the def's compile was started but not awaited.
    if (engine::Engine* eng = getEngine(vm)) {
        engine::DefDesc unused;
        if (!engine::getDefDesc(eng, defName, unused)) {
            std::fprintf(vm.errorOutput(),
                "audio_engine.newNode: no synthdef named \"%s\" is loaded "
                "(still compiling? `defSynth(...) await`, or use `play`, "
                "which waits for an in-flight compile)\n", defName);
        }
    }
    tzpl_SErr err;
    std::vector<engine::i64> args;
    if (hasValues) {
        auto* arr = vm.reg(argBase + 2).o;
        for (usize i = 0, n = ts::arraySize(arr); i < n; ++i) args.push_back(ts::arrayGetInt(arr, i));
        auto* names = vm.reg(argBase + 3).o;
        auto* counts = vm.reg(argBase + 4).o;
        auto* vals = vm.reg(argBase + 5).o;
        std::vector<engine::InputValue> values;
        usize at = 0, nv = ts::arraySize(vals);
        for (usize k = 0, n = ts::arraySize(names); k < n && k < ts::arraySize(counts); ++k) {
            engine::InputValue v;
            ts::Obj* nm = ts::arrayGetObj(names, k);
            v.port = nm ? ts::stringData(nm) : "";
            for (i64 c = ts::arrayGetInt(counts, k); c > 0 && at < nv; --c) v.values.push_back(ts::arrayGetFloat(vals, at++));
            values.push_back(std::move(v));
        }
        err = engine::newNode(defName, nodeID, args, values);
    } else if (hasArgs) {
        auto* arr = vm.reg(argBase + 2).o;
        for (usize i = 0, n = ts::arraySize(arr); i < n; ++i) args.push_back(ts::arrayGetInt(arr, i));
        err = engine::newNode(defName, nodeID, args);
    } else {
        err = engine::newNode(defName, nodeID);
    }
    // Record nodeID -> def name for the live engine so ui.control(node, name)
    // can look up the def's control specs. (Bundles are validated at submit,
    // so a failed go() can leave a stale entry; lookups re-validate anyway.)
    if (err == tzpl_errNone && !bridge::currentRenderContext()) {
        if (auto* ctx = getAppContext(vm)) {
            std::lock_guard<std::mutex> lock(ctx->nodeDefNamesMtx);
            ctx->nodeDefNames[static_cast<std::int64_t>(nodeID)] = defName;
            if (args.empty()) ctx->nodeDefArgs.erase(static_cast<std::int64_t>(nodeID));
            else ctx->nodeDefArgs[static_cast<std::int64_t>(nodeID)].assign(args.begin(), args.end());
        }
    }
    returnErr(vm, dst, err, __func__);
}

static void ffi_newNode(ts::VM& vm, u16 dst, u16, u16 argBase) { newNodeImpl(vm, dst, argBase, false); }
static void ffi_newNodeArgs(ts::VM& vm, u16 dst, u16, u16 argBase) { newNodeImpl(vm, dst, argBase, true); }
static void ffi_newNodeValues(ts::VM& vm, u16 dst, u16, u16 argBase) { newNodeImpl(vm, dst, argBase, true, true); }

// fn freeNode(nodeID: Int) -> Int
static void ffi_freeNode(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    if (!bridge::currentRenderContext()) {
        auto* ctx = getAppContext(vm);
        if (ctx) {
            std::lock_guard<std::mutex> lock(ctx->nodeDefNamesMtx);
            ctx->nodeDefNames.erase(static_cast<std::int64_t>(nodeID));
            ctx->nodeDefArgs.erase(static_cast<std::int64_t>(nodeID));
        }
        unbindWidgetsForNode(ctx, static_cast<std::int64_t>(nodeID));
    }
    returnErr(vm, dst, engine::freeNode(nodeID), __func__);
}

// fn freeAllCount(silo Int) -> Int
// Bundles holding freeAllNodes submitted to the silo so far (the app's
// "free all nodes" included); -1 with no engine or no such silo.
static void ffi_freeAllCount(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    vm.reg(dst).i = eng ? engine::freeAllCount(eng, (int)vm.reg(argBase).i) : -1;
}

// fn freeAllNodes() -> Int
static void ffi_freeAllNodes(ts::VM& vm, u16 dst, u16, u16) {
    if (!bridge::currentRenderContext()) {
        auto* ctx = getAppContext(vm);
        if (ctx) {
            std::lock_guard<std::mutex> lock(ctx->nodeDefNamesMtx);
            ctx->nodeDefNames.clear();
            ctx->nodeDefArgs.clear();
        }
        unbindWidgetsForNode(ctx, -1);
    }
    returnErr(vm, dst, engine::freeAllNodes(), __func__);
}

// fn channelOffset(offset: Int) -> Int
static void ffi_channelOffset(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto offset = static_cast<engine::i32>(vm.reg(argBase).i);
    returnErr(vm, dst, engine::channelOffset(offset), __func__);
}

// ---------------------------------------------------------------------------
// Connections
// ---------------------------------------------------------------------------

// fn connect(srcNode: Int, srcPort: Int, dstNode: Int, dstPort: Int) -> Int
static void ffi_connect(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr src{static_cast<engine::i64>(vm.reg(argBase).i),
                         static_cast<int>(vm.reg(argBase + 1).i)};
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase + 2).i),
                              static_cast<int>(vm.reg(argBase + 3).i)};
    returnErr(vm, dst, engine::connect(src, dst_port), __func__);
}

// fn connectX(srcNode: Int, srcPort: Int, dstNode: Int, dstPort: Int,
//             xfade: Float, curve: Int) -> Int
static void ffi_connectX(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr src{static_cast<engine::i64>(vm.reg(argBase).i),
                         static_cast<int>(vm.reg(argBase + 1).i)};
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase + 2).i),
                              static_cast<int>(vm.reg(argBase + 3).i)};
    f64 xfade = vm.reg(argBase + 4).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 5).i);
    returnErr(vm, dst, engine::connect(src, dst_port, xfade, curve), __func__);
}

// fn disconnectInput(dstNode: Int, dstPort: Int) -> Int
static void ffi_disconnectInput(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase).i),
                              static_cast<int>(vm.reg(argBase + 1).i)};
    returnErr(vm, dst, engine::disconnectInput(dst_port), __func__);
}

// fn disconnectInputX(dstNode: Int, dstPort: Int, xfade: Float, curve: Int) -> Int
static void ffi_disconnectInputX(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase).i),
                              static_cast<int>(vm.reg(argBase + 1).i)};
    f64 xfade = vm.reg(argBase + 2).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 3).i);
    returnErr(vm, dst, engine::disconnectInput(dst_port, xfade, curve), __func__);
}

// fn disconnectSource(srcNode: Int, srcPort: Int, dstNode: Int, dstPort: Int) -> Int
static void ffi_disconnectSource(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr src{static_cast<engine::i64>(vm.reg(argBase).i),
                         static_cast<int>(vm.reg(argBase + 1).i)};
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase + 2).i),
                              static_cast<int>(vm.reg(argBase + 3).i)};
    returnErr(vm, dst, engine::disconnectSource(src, dst_port), __func__);
}

// fn disconnectSourceX(srcNode: Int, srcPort: Int, dstNode: Int, dstPort: Int,
//                      xfade: Float, curve: Int) -> Int
static void ffi_disconnectSourceX(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr src{static_cast<engine::i64>(vm.reg(argBase).i),
                         static_cast<int>(vm.reg(argBase + 1).i)};
    engine::PortAddr dst_port{static_cast<engine::i64>(vm.reg(argBase + 2).i),
                              static_cast<int>(vm.reg(argBase + 3).i)};
    f64 xfade = vm.reg(argBase + 4).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 5).i);
    returnErr(vm, dst, engine::disconnectSource(src, dst_port, xfade, curve), __func__);
}

// fn disconnectOutput(srcNode: Int, srcPort: Int) -> Int
static void ffi_disconnectOutput(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr src{static_cast<engine::i64>(vm.reg(argBase).i),
                         static_cast<int>(vm.reg(argBase + 1).i)};
    returnErr(vm, dst, engine::disconnectOutput(src), __func__);
}

// fn disconnectNode(nodeID: Int) -> Int
static void ffi_disconnectNode(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    returnErr(vm, dst, engine::disconnectNode(nodeID), __func__);
}

// fn reconnectOutput(oldSrcNode: Int, oldSrcPort: Int,
//                    newSrcNode: Int, newSrcPort: Int,
//                    xfade: Float, curve: Int) -> Int
static void ffi_reconnectOutput(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::PortAddr oldSrc{static_cast<engine::i64>(vm.reg(argBase).i),
                            static_cast<int>(vm.reg(argBase + 1).i)};
    engine::PortAddr newSrc{static_cast<engine::i64>(vm.reg(argBase + 2).i),
                            static_cast<int>(vm.reg(argBase + 3).i)};
    f64 xfade = vm.reg(argBase + 4).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 5).i);
    returnErr(vm, dst, engine::reconnectOutput(oldSrc, newSrc, xfade, curve), __func__);
}

// fn replaceNode(oldNodeID: Int, newNodeID: Int, xfade: Float, curve: Int) -> Int
static void ffi_replaceNode(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto oldID = static_cast<engine::i64>(vm.reg(argBase).i);
    auto newID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    f64 xfade = vm.reg(argBase + 2).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 3).i);
    returnErr(vm, dst, engine::replaceNode(oldID, newID, xfade, curve), __func__);
}

// ---------------------------------------------------------------------------
// Parameter control
// ---------------------------------------------------------------------------

// Value operations on an input's stages (engine::setInput / setInputX /
// impulseInput). The wrappers in audio_engine.x give the convenient forms;
// these two primitives carry every one of them:
//
// fn inputOp(nodeID Int, port Int, name String, first Int, count Int,
//            values [Float], time Float, curve Int, op Int) -> Int
//   port >= 0 addresses the input by index, else by `name`. count == 0 and
//   first == 0 is the whole port; otherwise flat channels [first,
//   first + count), count 0 meaning values length. `values` broadcast
//   cyclically over the region.
// fn inputOpBox(nodeID Int, port Int, name String, offset [Int], extent [Int],
//               values [Float], time Float, curve Int, op Int) -> Int
//   A box region in shape coordinates (up to 4 dims; extent 0 = to the end).
// op: 0 set (time = ramp), 1 crossfade (time = xfade), 2 impulse.

enum InputOpKind { inputOpSet = 0, inputOpFade = 1, inputOpImpulse = 2 };

static std::vector<f64> regFloats(ts::VM& vm, u16 r) {
    auto* arr = vm.reg(r).o;
    usize n = ts::arraySize(arr);
    std::vector<f64> v(n);
    for (usize i = 0; i < n; ++i) v[i] = ts::arrayGetFloat(arr, i);
    return v;
}

static tzpl_SErr doInputOp(engine::i64 nodeID, int port, char const* name,
                           engine::Region const& region, std::vector<f64> const& vals,
                           f64 time, engine::FadeCurve curve, int op) {
    std::span<f64 const> v(vals);
    char const* nm = port >= 0 ? nullptr : name;
    engine::PortAddr addr{nodeID, port >= 0 ? port : 0};
    switch (op) {
        case inputOpSet:
            return nm ? engine::setInput(nodeID, nm, region, v, time, curve)
                      : engine::setInput(addr, region, v, time, curve);
        case inputOpFade:
            return nm ? engine::setInputX(nodeID, nm, region, v, time, curve)
                      : engine::setInputX(addr, region, v, time, curve);
        case inputOpImpulse:
            return nm ? engine::impulseInput(nodeID, nm, region, v)
                      : engine::impulseInput(addr, region, v);
    }
    return tzpl_errNotImplemented;
}

static void ffi_inputOp(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    int port = static_cast<int>(vm.reg(argBase + 1).i);
    char const* name = regString(vm, argBase + 2);
    int first = static_cast<int>(vm.reg(argBase + 3).i);
    int count = static_cast<int>(vm.reg(argBase + 4).i);
    std::vector<f64> vals = regFloats(vm, argBase + 5);
    f64 time = vm.reg(argBase + 6).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 7).i);
    int op = static_cast<int>(vm.reg(argBase + 8).i);
    engine::Region region = (first == 0 && count == 0)
        ? engine::Region::all()
        : engine::Region::channels(first, count > 0 ? count : (int)vals.size());
    returnErr(vm, dst, doInputOp(nodeID, port, name, region, vals, time, curve, op),
              __func__);
}

static void ffi_inputOpBox(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    int port = static_cast<int>(vm.reg(argBase + 1).i);
    char const* name = regString(vm, argBase + 2);
    auto* offArr = vm.reg(argBase + 3).o;
    auto* extArr = vm.reg(argBase + 4).o;
    std::vector<f64> vals = regFloats(vm, argBase + 5);
    f64 time = vm.reg(argBase + 6).f;
    auto curve = static_cast<engine::FadeCurve>(vm.reg(argBase + 7).i);
    int op = static_cast<int>(vm.reg(argBase + 8).i);
    // Dims are row-major and right-aligned in tzpl_Shape (a rank-r shape
    // fills the last r dims), so align the given coordinates to the right.
    u32 off[TZPL_MAX_RANK] = {}, ext[TZPL_MAX_RANK] = {};
    usize no = ts::arraySize(offArr), ne = ts::arraySize(extArr);
    if (no > TZPL_MAX_RANK || ne > TZPL_MAX_RANK) {
        returnErr(vm, dst, tzpl_errRegionOutOfRange, __func__);
        return;
    }
    for (usize i = 0; i < no; ++i)
        off[TZPL_MAX_RANK - no + i] = (u32)ts::arrayGetInt(offArr, i);
    for (usize i = 0; i < ne; ++i)
        ext[TZPL_MAX_RANK - ne + i] = (u32)ts::arrayGetInt(extArr, i);
    // Leading dims not given keep offset 0 and extent 0, which the engine
    // reads as "to the end": the whole of those dims.
    returnErr(vm, dst, doInputOp(nodeID, port, name, engine::Region::boxed(off, ext),
                                 vals, time, curve, op), __func__);
}

// fn setSharedInput(slot: Int, value: Float) -> Int
// Writes one slot of the process-global shared-input table, read by synths
// via the sharedIn ugen. Slots 0..2 are the mouse (owned by the app's
// poller); slots 3+ are free for user values. Plain store, no bundle, no
// scheduling -- takes effect within one sample.
static void ffi_setSharedInput(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int slot = static_cast<int>(vm.reg(argBase).i);
    engine::f32 val = static_cast<engine::f32>(vm.reg(argBase + 1).f);
    returnErr(vm, dst, engine::setSharedInput(slot, val), __func__);
}

// fn getSharedInput(slot: Int) -> Float
// Reads one slot of the shared-input table (0.0 for out-of-range slots).
static void ffi_getSharedInput(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int slot = static_cast<int>(vm.reg(argBase).i);
    vm.reg(dst).f = static_cast<f64>(engine::getSharedInput(slot));
}

// ---------------------------------------------------------------------------
// Buffers
// ---------------------------------------------------------------------------

// fn resizeBuffer(nodeID: Int, bufID: Int, numChannels: Int, length: Int) -> Int
static void ffi_resizeBuffer(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    auto bufID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    int numChannels = static_cast<int>(vm.reg(argBase + 2).i);
    auto length = static_cast<engine::i64>(vm.reg(argBase + 3).i);
    returnErr(vm, dst, engine::resizeBuffer(nodeID, bufID, numChannels, length),
              __func__);
}

// fn loadBuffer(nodeID: Int, bufID: Int, path: String) -> Int
// Loads an audio file into a node's buffer slot (bundled command; the file
// is read at bundle submit on the calling thread).
static void ffi_loadBuffer(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    auto bufID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    const char* path = regString(vm, argBase + 2);
    tzpl_SErr err = engine::loadBuffer(nodeID, bufID, path);
    // Record the path so ui.waveform can re-read the file for display.
    if (err == tzpl_errNone && !bridge::currentRenderContext()) {
        if (auto* ctx = getAppContext(vm)) {
            std::lock_guard<std::mutex> lock(ctx->bufferPathsMtx);
            ctx->bufferPaths[{static_cast<std::int64_t>(nodeID),
                              static_cast<std::int64_t>(bufID)}] = path;
        }
    }
    returnErr(vm, dst, err, __func__);
}

// fn fillBuffer(nodeID: Int, bufID: Int, numChans: Int, data: Array[Float]) -> Int
// Replaces a node's buffer slot with computed data (bundled command; the
// tzpl_Buffer is built at bundle record time on the calling thread, swapped
// in sample-accurately on the RT thread, and the old buffer is freed on the
// NRT thread). data is channel-concatenated (planar, matching tzpl_Buffer):
// data[c*frames + i], with frames = data length / numChans.
static void ffi_fillBuffer(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    auto bufID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    int numChans = static_cast<int>(vm.reg(argBase + 2).i);
    auto* arr = vm.reg(argBase + 3).o;
    auto total = static_cast<engine::i64>(ts::arraySize(arr));
    if (numChans < 1 || total <= 0 || total % numChans != 0) {
        returnErr(vm, dst, tzpl_errInternal, __func__);
        return;
    }
    engine::i64 frames = total / numChans;
    tzpl_Buffer* buffer = tzpl_createBuffer(numChans, frames);
    if (!buffer) { returnErr(vm, dst, tzpl_errInternal, __func__); return; }
    for (int c = 0; c < numChans; ++c) {
        for (engine::i64 i = 0; i < frames; ++i) {
            buffer->data[c][i] = ts::arrayGetFloat(arr, (size_t)(c * frames + i));
        }
    }
    tzpl_SErr err = engine::replaceBuffer(nodeID, bufID, buffer);
    if (err != tzpl_errNone) {
        // Not enqueued: the command never took ownership.
        tzpl_freeBuffer(buffer);
    } else if (!bridge::currentRenderContext()) {
        // The buffer no longer reflects any file: drop the stale path so
        // ui.waveform doesn't display outdated contents.
        if (auto* ctx = getAppContext(vm)) {
            std::lock_guard<std::mutex> lock(ctx->bufferPathsMtx);
            ctx->bufferPaths.erase({static_cast<std::int64_t>(nodeID),
                                    static_cast<std::int64_t>(bufID)});
        }
    }
    returnErr(vm, dst, err, __func__);
}

// fn loadSampleBank(nodeID: Int, bankID: Int, paths: Array[String],
//                   loKey: Array[Int], hiKey: Array[Int],
//                   loVel: Array[Int], hiVel: Array[Int],
//                   rootKey: Array[Int], loopStart: Array[Float],
//                   loopEnd: Array[Float]) -> Int
// Loads a pitch/velocity-mapped sample bank into a node's bank slot
// (bundled command). The parallel arrays describe one zone per element;
// negative rootKey / loopStart / loopEnd fall back to the file's instrument
// metadata (WAV smpl / AIFF INST), then to loKey / no loop. Files load and
// zones validate at record time on the calling thread, so a bad spec or
// missing file returns tzpl_errBadSampleBank synchronously; the RT-thread
// swap is a pointer store and is safe while notes sound.
static void ffi_loadSampleBank(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    auto bankID = static_cast<engine::i64>(vm.reg(argBase + 1).i);
    auto* paths = vm.reg(argBase + 2).o;
    auto* loKey = vm.reg(argBase + 3).o;
    auto* hiKey = vm.reg(argBase + 4).o;
    auto* loVel = vm.reg(argBase + 5).o;
    auto* hiVel = vm.reg(argBase + 6).o;
    auto* rootKey = vm.reg(argBase + 7).o;
    auto* loopStart = vm.reg(argBase + 8).o;
    auto* loopEnd = vm.reg(argBase + 9).o;

    size_t n = ts::arraySize(paths);
    if (n == 0 || ts::arraySize(loKey) != n || ts::arraySize(hiKey) != n
        || ts::arraySize(loVel) != n || ts::arraySize(hiVel) != n
        || ts::arraySize(rootKey) != n || ts::arraySize(loopStart) != n
        || ts::arraySize(loopEnd) != n) {
        returnErr(vm, dst, tzpl_errBadSampleBank, __func__);
        return;
    }

    std::vector<engine::SampleBankZoneSpec> zones(n);
    for (size_t i = 0; i < n; ++i) {
        ts::Obj* pathObj = ts::arrayGetObj(paths, i);
        if (!pathObj) { returnErr(vm, dst, tzpl_errBadSampleBank, __func__); return; }
        zones[i].path = ts::stringData(pathObj);
        zones[i].loKey = static_cast<int>(ts::arrayGetInt(loKey, i));
        zones[i].hiKey = static_cast<int>(ts::arrayGetInt(hiKey, i));
        zones[i].loVel = static_cast<int>(ts::arrayGetInt(loVel, i));
        zones[i].hiVel = static_cast<int>(ts::arrayGetInt(hiVel, i));
        zones[i].rootKey = static_cast<int>(ts::arrayGetInt(rootKey, i));
        zones[i].loopStart = ts::arrayGetFloat(loopStart, i);
        zones[i].loopEnd = ts::arrayGetFloat(loopEnd, i);
    }

    returnErr(vm, dst, engine::loadSampleBank(nodeID, bankID, zones), __func__);
}

// ---------------------------------------------------------------------------
// Note / voice management
// ---------------------------------------------------------------------------

// fn noteOn(nodeID: Int, noteID: Int, params: Array[Float]) -> Int
static void ffi_noteOn(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);

    // Extract float array from Tzopilotl Array[Float] object
    auto* arr = vm.reg(argBase + 2).o;
    int length = static_cast<int>(ts::arraySize(arr));

    // Convert f64 array to f32 (engine noteOn expects f32*)
    // Use a small stack buffer to avoid allocation
    constexpr int kMaxStackParams = 64;
    engine::f32 stackBuf[kMaxStackParams];
    engine::f32* params = stackBuf;
    std::unique_ptr<engine::f32[]> heapBuf;
    if (length > kMaxStackParams) {
        heapBuf = std::make_unique<engine::f32[]>(length);
        params = heapBuf.get();
    }
    for (int i = 0; i < length; ++i) {
        params[i] = static_cast<engine::f32>(ts::arrayGetFloat(arr, i));
    }

    returnErr(vm, dst, engine::noteOn(nodeID, noteID, length, params), __func__);
}

// fn noteOff(nodeID: Int, noteID: Int) -> Int
static void ffi_noteOff(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);
    returnErr(vm, dst, engine::noteOff(nodeID, noteID), __func__);
}

// fn allNotesOff(nodeID: Int) -> Int
static void ffi_allNotesOff(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    returnErr(vm, dst, engine::allNotesOff(nodeID), __func__);
}

// fn noteSetParams(nodeID: Int, noteID: Int, firstParam: Int,
//                  values: Array[Float]) -> Int
// fn noteSetParams(nodeID, noteID, firstParam, values, rampTime: Float) -> Int
// Parameter columns from firstParam (0 = the first note parameter), stepped
// or ramped over rampTime seconds.
static void noteSetParamsImpl(ts::VM& vm, u16 dst, u16 argBase, f64 rampTime);
static void ffi_noteSetParams(ts::VM& vm, u16 dst, u16, u16 argBase) {
    noteSetParamsImpl(vm, dst, argBase, 0.);
}
static void ffi_noteSetParamsRamp(ts::VM& vm, u16 dst, u16, u16 argBase) {
    noteSetParamsImpl(vm, dst, argBase, vm.reg(argBase + 4).f);
}
static void noteSetParamsImpl(ts::VM& vm, u16 dst, u16 argBase, f64 rampTime) {
    auto nodeID = static_cast<engine::i64>(vm.reg(argBase).i);
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);
    int first  = static_cast<int>(vm.reg(argBase + 2).i);

    auto* arr = vm.reg(argBase + 3).o;
    int length = static_cast<int>(ts::arraySize(arr));

    constexpr int kMaxStackParams = 64;
    engine::f32 stackBuf[kMaxStackParams];
    engine::f32* params = stackBuf;
    std::unique_ptr<engine::f32[]> heapBuf;
    if (length > kMaxStackParams) {
        heapBuf = std::make_unique<engine::f32[]>(length);
        params = heapBuf.get();
    }
    for (int i = 0; i < length; ++i) {
        params[i] = static_cast<engine::f32>(ts::arrayGetFloat(arr, i));
    }

    returnErr(vm, dst, engine::noteSetParamRange(nodeID, noteID, first, length, params, rampTime),
              "noteSetParams");
}


// ---------------------------------------------------------------------------
// Introspection
// ---------------------------------------------------------------------------

// fn listSynthDefs() Array[String]
// Returns an array of all registered node def names.
static void ffi_listSynthDefs(ts::VM& vm, u16 dst, u16, u16) {
    engine::Engine* eng = getEngine(vm);

    std::vector<std::string> names;
    if (eng) {
        engine::listNodeDefs(eng, names);
    }

    // Create a Tzopilotl Array[String]
    auto* arrType = vm.arrayType(vm.stringType());
    auto* arr = new ts::ObjArray(arrType);
    for (auto const& name : names) {
        auto* s = new ts::StringObj(name);
        arr->push(s);
    }
    vm.reg(dst).o = arr;
}

// fn hasSynthDef(name String) Bool
static void ffi_hasSynthDef(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    engine::DefDesc d;
    vm.reg(dst).i = eng && engine::getDefDesc(eng, regString(vm, argBase), d) ? 1 : 0;
}

// fn defPortNames(name String, outs Bool) [String]
// The def's input (or output) port names, in port order; empty if no such def.
static void ffi_defPortNames(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    bool outs = vm.reg(argBase + 1).i != 0;
    engine::DefDesc d;
    auto* arr = new ts::ObjArray(vm.arrayType(vm.stringType()));
    if (eng && engine::getDefDesc(eng, regString(vm, argBase), d)) {
        for (auto const& p : outs ? d.outs : d.ins) arr->push(new ts::StringObj(p.name));
    }
    vm.reg(dst).o = arr;
}

// fn defPortData(name String, outs Bool) [Float]
// kDefPortFields numbers per port: rank, 4 dims (those in use first, then
// 1s), element type, hasSpec, spec lo / hi / init, warp, kind, rate.
// audio_engine.x (defInputs / defOutputs) turns these into DefPort structs.
static constexpr int kDefPortFields = 13;
static ts::Obj* defPortDataArray(ts::VM& vm, engine::DefDesc const* d, bool outs) {
    auto* arr = new ts::PodArray<f64>(vm.arrayType(vm.floatType()));
    if (d) {
        auto const& ports = outs ? d->outs : d->ins;
        arr->v.reserve(ports.size() * kDefPortFields);
        for (auto const& p : ports) {
            int rank = (int)p.type.shape.rank;
            arr->v.push_back(rank);
            for (int i = 0; i < TZPL_MAX_RANK; ++i)
                arr->v.push_back(i < rank ? p.type.shape.dims[TZPL_MAX_RANK - rank + i] : 1);
            arr->v.push_back((int)p.type.elem);
            arr->v.push_back(p.hasSpec ? 1. : 0.);
            arr->v.push_back(p.spec.lo);
            arr->v.push_back(p.spec.hi);
            arr->v.push_back(p.spec.init);
            arr->v.push_back((int)p.spec.warp);
            arr->v.push_back((int)p.spec.kind);
            arr->v.push_back((int)p.type.rate);
        }
    }
    return arr;
}

static void ffi_defPortData(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    bool outs = vm.reg(argBase + 1).i != 0;
    engine::DefDesc d;
    bool ok = eng && engine::getDefDesc(eng, regString(vm, argBase), d);
    vm.reg(dst).o = defPortDataArray(vm, ok ? &d : nullptr, outs);
}

// fn defPortData(name String, outs Bool, args [Int]) [Float]
// The same for a node made with instantiation arguments `args`; empty if
// the def refuses them.
static void ffi_defPortDataArgs(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    bool outs = vm.reg(argBase + 1).i != 0;
    auto* in = vm.reg(argBase + 2).o;
    std::vector<engine::i64> args;
    for (usize i = 0, n = ts::arraySize(in); i < n; ++i) args.push_back(ts::arrayGetInt(in, i));
    engine::DefDesc d;
    bool ok = eng && engine::getDefDesc(eng, regString(vm, argBase), args, d) == tzpl_errNone;
    vm.reg(dst).o = defPortDataArray(vm, ok ? &d : nullptr, outs);
}

// fn defNoteParamNames(name String) [String]
// fn defNoteParamData(name String) [Float]
// A voiced def's note parameters (gate first; none when its plugin does not
// describe them): kNoteParamFields numbers each -- first column, columns,
// spec lo / hi / init, warp, initOnly. audio_engine.x (defNoteParams) turns
// these into NoteParamPort structs.
static constexpr int kNoteParamFields = 7;
static void ffi_defNoteParamNames(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    engine::DefDesc d;
    auto* arr = new ts::ObjArray(vm.arrayType(vm.stringType()));
    if (eng && engine::getDefDesc(eng, regString(vm, argBase), d)) {
        for (auto const& np : d.noteParams) arr->push(new ts::StringObj(np.name));
    }
    vm.reg(dst).o = arr;
}

static void ffi_defNoteParamData(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    engine::DefDesc d;
    auto* arr = new ts::PodArray<f64>(vm.arrayType(vm.floatType()));
    if (eng && engine::getDefDesc(eng, regString(vm, argBase), d)) {
        arr->v.reserve(d.noteParams.size() * kNoteParamFields);
        for (auto const& np : d.noteParams) {
            arr->v.push_back(np.firstColumn);
            arr->v.push_back(np.numColumns);
            arr->v.push_back(np.spec.lo);
            arr->v.push_back(np.spec.hi);
            arr->v.push_back(np.spec.init);
            arr->v.push_back((int)np.spec.warp);
            arr->v.push_back(np.initOnly ? 1. : 0.);
        }
    }
    vm.reg(dst).o = arr;
}

// fn defArgNames(name String) [String]
// fn defArgDefaults(name String) [Int]
// The instantiation arguments newNode takes for the def, and their defaults.
static void ffi_defArgNames(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    engine::DefDesc d;
    auto* arr = new ts::ObjArray(vm.arrayType(vm.stringType()));
    if (eng && engine::getDefDesc(eng, regString(vm, argBase), d)) {
        for (auto const& a : d.args) arr->push(new ts::StringObj(a.name));
    }
    vm.reg(dst).o = arr;
}

static void ffi_defArgDefaults(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Engine* eng = getEngine(vm);
    engine::DefDesc d;
    auto* arr = new ts::PodArray<i64>(vm.arrayType(vm.intType()));
    if (eng && engine::getDefDesc(eng, regString(vm, argBase), d)) {
        for (auto const& a : d.args) arr->v.push_back(a.init);
    }
    vm.reg(dst).o = arr;
}

// What the last failed defineGraphRaw on this thread reported.
static thread_local std::string tGraphError;

// fn defineGraphRaw(name String, nodes [String],
//                   links [Int],          -- srcNode, srcPort, dstNode, dstPort each
//                   valueAddrs [Int],     -- node, port, count each
//                   valueData [Float],    -- the counts' values, concatenated
//                   inletNames [String],
//                   inletDsts [Int],      -- inlet, node, port each
//                   inletSpecs [Float],   -- hasSpec, lo, hi, init, warp each inlet
//                   outletNames [String],
//                   outlets [Int],        -- node, port each
//                   tags [String],
//                   argNames [String],    -- the graph def's own arguments
//                   argInits [Int],       -- and their defaults
//                   nodeArgs [Int]) Int   -- per sized node: node, count, then
//                                         -- per size: its length n, and n x (op, value),
//                                         -- an expression in postfix order
//                                         -- (GraphDefDesc::ArgOp: 0 constant, 1 argument
//                                         -- by index, 2 add, 3 multiply, 4 divide, 5 lcm,
//                                         -- 6 divide rounding up)
//
// The overload with four more arrays adds the graph def's buffers and
// sample banks (GraphDefDesc::buffers / banks):
//                   bufNames [String],
//                   bufBinds [Int],       -- buffer, node, the node's buffer ID each
//                   bankNames [String],
//                   bankBinds [Int]) Int  -- bank, node, the node's bank ID each
// A GraphDefDesc, flattened (see engine::defineGraph). graphdef.x builds it.
static void defineGraphRaw(ts::VM& vm, u16 dst, u16 argBase, bool withStores) {
    engine::Engine* eng = getEngine(vm);
    tGraphError.clear();
    if (!eng) { vm.reg(dst).i = tzpl_errAudioNotInitialized; return; }

    auto strings = [&](int a) {
        std::vector<std::string> out;
        auto* arr = vm.reg(argBase + a).o;
        usize n = ts::arraySize(arr);
        for (usize i = 0; i < n; ++i) out.emplace_back(ts::stringData(ts::arrayGetObj(arr, i)));
        return out;
    };
    auto ints = [&](int a) {
        std::vector<int> out;
        auto* arr = vm.reg(argBase + a).o;
        usize n = ts::arraySize(arr);
        for (usize i = 0; i < n; ++i) out.push_back((int)ts::arrayGetInt(arr, i));
        return out;
    };
    auto floats = [&](int a) {
        std::vector<double> out;
        auto* arr = vm.reg(argBase + a).o;
        usize n = ts::arraySize(arr);
        for (usize i = 0; i < n; ++i) out.push_back(ts::arrayGetFloat(arr, i));
        return out;
    };
    auto malformed = [&](char const* what) {
        tGraphError = std::format("defineGraphRaw: malformed {}", what);
        vm.reg(dst).i = tzpl_errInternal;
    };

    engine::GraphDefDesc d;
    d.name = regString(vm, argBase);
    d.nodes = strings(1);
    auto links = ints(2);
    if (links.size() % 4) return malformed("links");
    for (usize i = 0; i < links.size(); i += 4)
        d.links.push_back({links[i], links[i + 1], links[i + 2], links[i + 3]});

    auto vaddrs = ints(3);
    auto vdata = floats(4);
    if (vaddrs.size() % 3) return malformed("valueAddrs");
    usize at = 0;
    for (usize i = 0; i < vaddrs.size(); i += 3) {
        int count = vaddrs[i + 2];
        if (count < 0 || at + (usize)count > vdata.size()) return malformed("valueData");
        d.values.push_back({vaddrs[i], vaddrs[i + 1],
                            std::vector<engine::f64>(vdata.begin() + at, vdata.begin() + at + count)});
        at += (usize)count;
    }

    auto inletNames = strings(5);
    auto inletDsts = ints(6);
    auto inletSpecs = floats(7);
    if (inletDsts.size() % 3) return malformed("inletDsts");
    if (inletSpecs.size() != inletNames.size() * 5) return malformed("inletSpecs");
    for (usize i = 0; i < inletNames.size(); ++i) {
        engine::GraphDefDesc::Inlet in;
        in.name = inletNames[i];
        if (inletSpecs[i * 5] != 0.) {
            in.hasSpec = true;
            in.spec.lo = inletSpecs[i * 5 + 1];
            in.spec.hi = inletSpecs[i * 5 + 2];
            in.spec.init = inletSpecs[i * 5 + 3];
            in.spec.warp = (tzpl_ControlWarp)(int)inletSpecs[i * 5 + 4];
            in.spec.kind = tzpl_ckContinuous;
        }
        d.inlets.push_back(std::move(in));
    }
    for (usize i = 0; i < inletDsts.size(); i += 3) {
        int k = inletDsts[i];
        if (k < 0 || k >= (int)d.inlets.size()) return malformed("inletDsts");
        d.inlets[k].dsts.push_back({inletDsts[i + 1], inletDsts[i + 2]});
    }

    auto outletNames = strings(8);
    auto outlets = ints(9);
    if (outlets.size() != outletNames.size() * 2) return malformed("outlets");
    for (usize i = 0; i < outletNames.size(); ++i)
        d.outlets.push_back({outletNames[i], outlets[i * 2], outlets[i * 2 + 1]});
    d.tags = strings(10);

    auto argNames = strings(11);
    auto argInits = ints(12);
    if (argInits.size() != argNames.size()) return malformed("argInits");
    for (usize i = 0; i < argNames.size(); ++i) d.args.push_back({argNames[i], argInits[i]});
    auto nodeArgs = ints(13);
    for (usize i = 0; i < nodeArgs.size();) {
        if (i + 2 > nodeArgs.size()) return malformed("nodeArgs");
        engine::GraphDefDesc::NodeArgs na;
        na.node = nodeArgs[i];
        int count = nodeArgs[i + 1];
        i += 2;
        if (count < 0) return malformed("nodeArgs");
        for (int k = 0; k < count; ++k) {
            // one size: its length, then that many (op, value) pairs
            if (i >= nodeArgs.size()) return malformed("nodeArgs");
            auto len = nodeArgs[i++];
            if (len < 1 || i + (usize)len * 2 > nodeArgs.size()) return malformed("nodeArgs");
            engine::GraphDefDesc::ArgRef r;
            for (int j = 0; j < (int)len; ++j, i += 2) r.expr.push_back({(int)nodeArgs[i], nodeArgs[i + 1]});
            na.args.push_back(std::move(r));
        }
        d.nodeArgs.push_back(std::move(na));
    }

    if (withStores) {
        auto stores = [&](int namesArg, std::vector<engine::GraphDefDesc::Store>& out) {
            for (std::string& n : strings(namesArg)) out.push_back({std::move(n), {}});
            auto binds = ints(namesArg + 1);
            if (binds.size() % 3) return false;
            for (usize i = 0; i < binds.size(); i += 3) {
                int k = binds[i];
                if (k < 0 || k >= (int)out.size()) return false;
                out[(usize)k].binds.push_back({binds[i + 1], (engine::i64)binds[i + 2]});
            }
            return true;
        };
        if (!stores(14, d.buffers)) return malformed("bufBinds");
        if (!stores(16, d.banks)) return malformed("bankBinds");
    }

    vm.reg(dst).i = engine::defineGraph(eng, d, &tGraphError);
}

static void ffi_defineGraphRaw(ts::VM& vm, u16 dst, u16, u16 argBase) {
    defineGraphRaw(vm, dst, argBase, false);
}

static void ffi_defineGraphRawStores(ts::VM& vm, u16 dst, u16, u16 argBase) {
    defineGraphRaw(vm, dst, argBase, true);
}

// fn graphDefError() String -- why the last defineGraphRaw failed ("" if it did not)
static void ffi_graphDefError(ts::VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).o = new ts::StringObj(tGraphError);
}

// ---------------------------------------------------------------------------
// Silo VM management
// ---------------------------------------------------------------------------

// Command that installs compiled code on the RT VM, owning the CompileResult.
// doNRT deletes the CompileResult after the RT thread has processed it.
// ---------------------------------------------------------------------------
// Silo task scheduler: self-rescheduling coroutine tasks on a silo's RT thread.
// ---------------------------------------------------------------------------
//
// `spawn(clock, coro)` (silo-side) adds a `fn() Float` trampoline (resumes the
// coroutine, returns the next beat-delta) to the owning silo's pool. Once per
// block the silo merges task wakeups with its scheduled commands in time
// order (Silo::taskNextFn_ / taskRunFn_): each task fires at the exact
// (fractional) sample its beat falls on, with the silo's event time set
// there, so the notes it plays land on that sample. A task is rescheduled at
// its beat + the returned delta (no jitter accumulates), or dropped when the
// delta is <= 0 (coroutine done / explicit stop). No RT
// allocation: entries come from a fixed pool. Handlers are GC-rooted via a root
// scanner registered on the silo VM (markRoots).

// The silo whose VM code is currently executing (start() / a task handler), so
// silo-side FFIs (spawn, note events) target the right silo. Thread-local
// because silos 1..N run on separate worker threads.
static thread_local engine::Silo* gCurrentSilo = nullptr;

// A cross-silo actor message sitting in a silo's outbox. A fixed POD (no heap)
// so it can be pushed by value on the RT thread into the lock-free outbox ring;
// the main NRT thread pops it and forwards it to the destination silo (or an NRT
// actor). A message whose encoded payload exceeds kMaxBytes is REJECTED by
// siloOutbox (it returns an error, not enqueued) -- never truncated.
struct OutboxMsg {
    // Max encoded-Msg (TZB -- see shared/tzpl_sexpr_bin.hpp for the layout and
    // lang/docs/FFI_Guide.html section 15 for the format) payload per message.
    // At ~9 bytes per immediate
    // value (1 tag + 8 data) this holds a few hundred elements, e.g. a control
    // vector or a chord, with headroom. Sized to the outbox ring: kOutboxCap
    // entries are preallocated, so this is the per-slot cost (see kOutboxCap).
    static constexpr int kMaxBytes = 4096;
    int           targetSilo = -1;   // destination silo index (-1 = NRT actor)
    ts::SymbolPtr name = nullptr;    // destination actor name
    uint32_t      len = 0;
    uint8_t       buf[kMaxBytes];    // encoded Msg bytes (rejected if over)
};

struct SiloTaskScheduler {
    static constexpr int kMaxTasks = 256;
    static constexpr int kOutboxCap = 256;
    struct Entry {
        int    clock = 0;
        f64    beatTime = 0.;
        ts::Obj* handler = nullptr;   // fn() Float trampoline (null = free slot)
        i64    id = 0;
        Entry* next = nullptr;
    };
    Entry  pool_[kMaxTasks];
    Entry* free_ = nullptr;
    Entry* active_ = nullptr;
    ts::Obj* inFlight_ = nullptr;     // handler mid-call (GC root)
    i64    actorsBlock_ = -1;         // block whose ready actors already ran
    i64    nextId_ = 1;
    ts::VM* vm_ = nullptr;
    // Outbound actor messages: pushed by this silo's RT thread, drained by the
    // main NRT thread (single-producer / single-consumer).
    engine::AtomicFifo<OutboxMsg> outbox_{kOutboxCap};

    explicit SiloTaskScheduler(ts::VM* vm) : vm_(vm) {
        for (int i = 0; i < kMaxTasks - 1; ++i) pool_[i].next = &pool_[i + 1];
        pool_[kMaxTasks - 1].next = nullptr;
        free_ = &pool_[0];
    }

    i64 addTask(int clock, f64 beatTime, ts::Obj* handler) {
        if (!free_) return -1;
        Entry* e = free_; free_ = free_->next;
        e->clock = clock; e->beatTime = beatTime; e->handler = handler;
        e->id = nextId_++; e->next = active_; active_ = e;
        return e->id;
    }

    bool cancel(i64 id) {
        for (Entry** pp = &active_; *pp; pp = &(*pp)->next) {
            if ((*pp)->id == id) {
                Entry* e = *pp; *pp = e->next;
                e->handler = nullptr; e->next = free_; free_ = e;
                return true;
            }
        }
        return false;
    }

    // Panic: return every active task entry to the free pool. Pool storage
    // only -- safe on the RT thread.
    void clearAll() {
        while (active_) {
            Entry* e = active_; active_ = e->next;
            e->handler = nullptr; e->next = free_; free_ = e;
        }
    }

    // The absolute fractional sample time of the next task wakeup or actor
    // timer, +inf if none.
    f64 nextTime(engine::Silo* s) {
        f64 t = INFINITY;
        int nclk = (int)s->tempoClocks_.size();
        for (Entry* e = active_; e; e = e->next) {
            if (e->clock < 0 || e->clock >= nclk) continue;
            t = std::min(t, s->tempoClocks_[e->clock].sampleAtBeat(e->beatTime));
        }
        if (vm_ && nclk > 0) {
            // Ready actors resume once at the start of each block.
            if (vm_->hasReadyActors() && actorsBlock_ != s->blockStart_)
                t = std::min(t, (f64)s->blockStart_);
            f64 b = vm_->nextActorTimerBeat();
            if (b < INFINITY) t = std::min(t, s->tempoClocks_[0].sampleAtBeat(b));
        }
        return t;
    }

    // Fire every task due at or before `time` (gCurrentSilo already set by
    // the wrapper; the silo's event time is `time`).
    void run(f64 time, engine::Silo* s) {
        int nclk = (int)s->tempoClocks_.size();
        constexpr f64 kEps = 1e-7;
        Entry** pp = &active_;
        while (*pp) {
            Entry* e = *pp;
            bool badClock = e->clock < 0 || e->clock >= nclk;
            if (!badClock && s->tempoClocks_[e->clock].sampleAtBeat(e->beatTime) <= time + kEps) {
                inFlight_ = e->handler;
                vm_->makeCurrent();
                ts::Word r = vm_->callCallable(e->handler, nullptr, 0);
                inFlight_ = nullptr;
                f64 delta = r.f;
                if (delta > 0.0 && std::isfinite(delta)) {
                    e->beatTime += delta;     // reschedule from its own beat
                    pp = &e->next;
                } else {
                    *pp = e->next; e->handler = nullptr; e->next = free_; free_ = e;
                }
            } else {
                pp = &e->next;
            }
        }

        // Drive any actors living in this silo's VM against tempo clock 0, so a
        // silo actor's `await delay(n)` resolves on the audio beat. Bounded so
        // a burst can't overrun the block.
        if (vm_ && nclk > 0) {
            engine::TempoClock const& clk = s->tempoClocks_[0];
            f64 beat = clk.ramp_.secondsToBeats((time - (f64)clk.epochSample_) / clk.sampleRate_);
            actorsBlock_ = s->blockStart_;
            vm_->makeCurrent();
            vm_->tickActors(beat + kEps, /*budget=*/64);
        }
    }

    void markRoots(ts::TracingGC& gc) {
        for (Entry* e = active_; e; e = e->next) {
            if (e->handler) gc.mark(static_cast<ts::GCObj*>(e->handler));
        }
        if (inFlight_) gc.mark(static_cast<ts::GCObj*>(inFlight_));
    }
};

// Silo block-loop hooks (match Silo::TaskNextFn / TaskRunFn).
static f64 siloTaskNext(void* sched, engine::Silo* s) {
    if (!sched) return INFINITY;
    return static_cast<SiloTaskScheduler*>(sched)->nextTime(s);
}

static void siloTaskRun(void* sched, engine::Silo* s, f64 time) {
    if (!sched) return;
    engine::Silo* prev = gCurrentSilo;
    gCurrentSilo = s;
    static_cast<SiloTaskScheduler*>(sched)->run(time, s);
    gCurrentSilo = prev;
}

// Installs newly compiled silo code. The CODE half is swapped wholesale: the
// caller builds the complete new image off the audio thread (from the compiler
// target's authoritative code layout) and ships the pointer, so doRT only does an
// O(1) pointer swap -- the heavy work (builtins + modules + functions) never
// touches the RT thread. The DATA half (var/let, much smaller) is appended in
// place via the RT-safe TLSF segment. doNRT retires the old image + the result.
struct SiloCodeSwapCmd : engine::Command {
    ts::CodeImage*     newImage_;   // built on NRT, swapped in on RT
    ts::CompileResult* dataResult_; // newDataGlobals + dynvars for installData
    ts::CodeImage*     oldImage_ = nullptr;
    SiloCodeSwapCmd(ts::CodeImage* img, ts::CompileResult* dr)
        : newImage_(img), dataResult_(dr) {}
    void doRT(engine::Silo* s) override {
        auto* vm = static_cast<ts::VM*>(s->vm_);
        if (vm) {
            vm->makeCurrent();
            oldImage_ = vm->swapCodeImage(newImage_);   // O(1)
            vm->installData(*dataResult_);              // append data in place
        } else {
            oldImage_ = newImage_;  // no VM: hand the image straight to retirement
        }
    }
    bool doNRT(engine::Silo* s) override {
        delete oldImage_;     // retire the replaced image (frees only its slots)
        delete dataResult_;
        return true;
    }
};

// Build a fresh immutable code image from the compiler target's authoritative
// code layout. Read on the NRT thread from the target (never from the live silo
// VM's image, which the RT thread may be swapping) -- the target is NRT-owned.
// Captures every code slot, including this compile's redefinitions (codegen wrote
// the new CodeBlock* into the target's existing slot). The work is O(image size)
// but runs off the audio thread; the RT thread only swaps the resulting pointer.
static ts::CodeImage* buildSiloCodeImage(const ts::VMTarget& target) {
    auto* img = new ts::CodeImage();
    img->slots.reserve(target->codeGlobals.size());
    for (auto const& slot : target->codeGlobals) img->slots.push_back(slot.value);
    return img;
}

// Resolves a siloLoad completion Future once the preceding install (+ optional
// main-block run) command has landed on the silo. Chained AFTER those commands,
// so the silo's ordered FIFO guarantees everything queued before it -- the part's
// node graph, attachVM, and the code install -- has been processed.
//
// doNRT runs on the engine's NRT cleanup thread when audio is running, or inline
// on the caller (script) thread when audio is stopped. The inline case already
// holds the main NRTVM mutex (the script runs under it), so re-locking would
// deadlock -- guard by comparing to the registering thread id (the renderDone
// pattern). Either way the main VM is made current so the result String and the
// future resolution land in the main VM's heap, not the silo's.
struct SiloLoadCompleteCmd : engine::Command {
    ts::NRTVM*       nrtvm_;
    ts::Future*      future_;
    std::string      result_;       // "" on success, error message otherwise
    std::thread::id  regThread_;
    SiloLoadCompleteCmd(ts::NRTVM* nrtvm, ts::Future* fut, std::string result,
                        std::thread::id regThread)
        : nrtvm_(nrtvm), future_(fut), result_(std::move(result)), regThread_(regThread) {}
    void doRT(engine::Silo*) override {}   // nothing on the RT thread
    bool doNRT(engine::Silo*) override {
        if (std::this_thread::get_id() == regThread_) {
            // Inline (audio stopped): script thread, main VM current + mutex held.
            nrtvm_->vm.makeCurrent();
            ts::Word w; w.o = new ts::StringObj(result_);
            nrtvm_->vm.resolveExternalFuture(future_, &w, 1);
        } else {
            std::lock_guard<std::mutex> lk(nrtvm_->mtx);
            nrtvm_->vm.makeCurrent();
            ts::Word w; w.o = new ts::StringObj(result_);
            nrtvm_->vm.resolveExternalFuture(future_, &w, 1);
            nrtvm_->cv.notify_all();
        }
        return true;
    }
};

// Calls the silo module's start() entry -- the global at `startIdx_`, recorded
// by siloLoad from the module's exported functions. Scheduled on the silo's
// TempoClock so all silos' starts fire on one common beat. The global holds an
// immortal CodeBlock (functions aren't GC objects), so no rooting is needed.
struct SiloRunStartCmd : engine::Command {
    int startIdx_;
    void* expectedVm_;   // the VM startIdx_ was recorded against
    SiloRunStartCmd(int startIdx, void* expectedVm)
        : startIdx_(startIdx), expectedVm_(expectedVm) {}
    void doRT(engine::Silo* s) override {
        auto* vm = static_cast<ts::VM*>(s->vm_);
        // A detach (or detach + re-attach) between scheduling and this beat
        // invalidates startIdx_: it indexes the OLD VM's globals. Run only
        // against the exact VM it was recorded for.
        if (vm != expectedVm_) return;
        if (vm && startIdx_ >= 0) {
            engine::Silo* prev = gCurrentSilo;
            gCurrentSilo = s;                 // so start() -> spawn targets this silo
            vm->makeCurrent();
            auto* cb = static_cast<ts::CodeBlock*>(vm->global((u32)startIdx_).p);
            if (cb) vm->callFunction(cb, nullptr, 0);
            vm->gcHeartbeat();
            gCurrentSilo = prev;
        }
    }
    bool doNRT(engine::Silo*) override { return true; }
};

// Panic: clear the silo's task scheduler (delay()-parked silo tasks stop
// getting woken; their coroutines become garbage for the silo VM's GC).
struct ClearSiloTasksCmd : engine::Command {
    void doRT(engine::Silo* s) override {
        if (s->taskSched_) {
            auto* ts = static_cast<SiloTaskScheduler*>(s->taskSched_);
            ts->clearAll();                 // sched()/spawn(coroutine) tasks
            // Also halt delay-driven actors (spawn(behavior, msg)): their
            // `await delay(n)` loops live in the silo VM's async timers, not
            // the task scheduler, so clearAll() above would leave them running.
            if (ts->vm_) ts->vm_->clearAsyncTimers();
        }
    }
    bool doNRT(engine::Silo*) override { return true; }
};

// Installs the per-silo task scheduler + block-loop hooks onto the silo (RT
// thread). The scheduler itself is owned by SiloVMState and freed on detach.
struct SetSiloTaskSchedCmd : engine::Command {
    SiloTaskScheduler* sched_;
    explicit SetSiloTaskSchedCmd(SiloTaskScheduler* sched) : sched_(sched) {}
    void doRT(engine::Silo* s) override {
        s->taskSched_ = sched_;
        s->taskNextFn_ = &siloTaskNext;
        s->taskRunFn_ = &siloTaskRun;
    }
    bool doNRT(engine::Silo*) override { return true; }
};

// Command that detaches the VM and its task scheduler from the silo and
// deletes both on the NRT thread. The scheduler's hooks must go in the same
// doRT as the VM: left installed, the silo keeps running the VM's tasks and
// actors while doNRT deletes the VM (a stopped melody plays on, a note sounds
// after allNotesOff, and the freed VM memory is written to).
struct DetachAndDeleteVMCmd : engine::Command {
    ts::VM* vm_;
    SiloTaskScheduler* sched_;
    DetachAndDeleteVMCmd(ts::VM* vm, SiloTaskScheduler* sched) : vm_(vm), sched_(sched) {}
    void doRT(engine::Silo* s) override {
        s->vm_ = nullptr;
        s->heartbeatFn_ = nullptr;
        if (s->taskSched_ == sched_) {
            s->taskSched_ = nullptr;
            s->taskNextFn_ = nullptr;
            s->taskRunFn_ = nullptr;
        }
    }
    bool doNRT(engine::Silo* s) override {
        delete sched_;
        delete vm_;
        return true;
    }
};

// Send a linked list of commands directly to a silo, bypassing the bundle API.
// When audio is not running, commands execute synchronously on the caller's thread.
static void sendCmdListToSilo(engine::Engine* eng, int siloIndex,
                              engine::Command* head) {
    engine::Silo& silo = eng->silos_[siloIndex];
    if (engine::isAudioRunning(eng)) {
        silo.from_nrt_.push(head);
    } else {
        engine::Command* cmd = head;
        while (cmd) {
            engine::Command* next = cmd->next_;
            while (!cmd->run(&silo)) {}
            delete cmd;
            cmd = next;
        }
    }
}

// Send a single command directly to a silo.
static void sendCmdToSilo(engine::Engine* eng, int siloIndex,
                          engine::Command* cmd) {
    cmd->next_ = nullptr;
    sendCmdListToSilo(eng, siloIndex, cmd);
}

// fn attachVM(siloIndex: Int) -> Int
static void ffi_attachVM(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx->engine;
    int siloIndex = static_cast<int>(vm.reg(argBase).i);

    if (siloIndex < 0 || siloIndex >= (int)ctx->siloVMs.size()) {
        returnErr(vm, dst, tzpl_errSiloOutOfRange, __func__);
        return;
    }
    auto& state = ctx->siloVMs[siloIndex];
    if (state.vm) {
        returnErr(vm, dst, tzpl_errAlreadyAdded, __func__);
        return;
    }

    // Create rt_restricted target and VM. Construction config (pool size,
    // stack limits, GC/MMU tuning) comes from the app's language settings via
    // AppContext::siloVMConfig; its defaults are the RT preset.
    state.target = ctx->compiler->createTarget(/*rtRestricted=*/true);
    ts::TypeUniverse& types = ctx->nrtvm->vm.typeUniverse();
    state.vm = new ts::VM(ctx->siloVMConfig, types, state.target);
    state.vm->setUserData(ctx);

    // Create a separate module compiler so modules compiled for this
    // target get their own cache (distinct from the NRT target's cache).
    // includePaths()/systemPaths() return snapshots; a project registered
    // after this attach is propagated by the GUI (registerProjectFor adds
    // to every attached silo's compiler).
    state.moduleCompiler = std::make_unique<ts::ModuleCompiler>(
        *ctx->compiler,
        ctx->moduleCompiler->includePaths(),
        ctx->moduleCompiler->systemPaths());

    // Persistent incremental compile context: one TypeChecker shared across all
    // siloLoad/siloEval calls on this silo, so redefining a function reuses its
    // global index (live code picks up the new body) instead of allocating a new
    // slot the old code never sees. Builtins/imports are registered once (on the
    // first compile) and installed into the silo VM like any other new global.
    state.incCompiler = std::make_unique<ts::IncrementalCompiler>(
        *ctx->compiler, state.target, *state.moduleCompiler);

    // Per-silo task scheduler (spawn'd coroutine tasks). GC-rooted on the silo VM.
    auto* sched = new SiloTaskScheduler(state.vm);
    state.taskSched = sched;
    state.vm->addExtraRootScanner([sched](ts::TracingGC& gc) { sched->markRoots(gc); });

    // Attach VM to silo (sets vm_ and heartbeatFn_ on the RT thread)
    sendCmdToSilo(eng, siloIndex, new AttachVMCmd(state.vm));
    // Wire the task scheduler + per-sample tick onto the silo (RT thread).
    sendCmdToSilo(eng, siloIndex, new SetSiloTaskSchedCmd(sched));

    returnErr(vm, dst, tzpl_errNone, __func__);
}

// fn detachVM(siloIndex: Int) -> Int
static void ffi_detachVM(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx->engine;
    int siloIndex = static_cast<int>(vm.reg(argBase).i);

    if (siloIndex < 0 || siloIndex >= (int)ctx->siloVMs.size()) {
        returnErr(vm, dst, tzpl_errSiloOutOfRange, __func__);
        return;
    }
    auto& state = ctx->siloVMs[siloIndex];
    if (!state.vm) {
        returnErr(vm, dst, tzpl_errNodeNotFound, __func__);
        return;
    }

    // Transfer VM ownership to the command. doRT nulls silo->vm_,
    // doNRT deletes the VM on the engine's NRT command thread.
    sendCmdToSilo(eng, siloIndex, new DetachAndDeleteVMCmd(
        state.vm, static_cast<SiloTaskScheduler*>(state.taskSched)));

    state.vm = nullptr;
    state.taskSched = nullptr;   // owned by the command now (outbox pump skips it)
    // Tear down the incremental compile context before its moduleCompiler/target.
    state.incCompiler.reset();
    state.target.reset();
    state.moduleCompiler.reset();

    returnErr(vm, dst, tzpl_errNone, __func__);
}

// fn siloEval(siloIndex: Int, code: String) -> Int
static void ffi_siloEval(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx->engine;
    int siloIndex = static_cast<int>(vm.reg(argBase).i);
    const char* code = regString(vm, argBase + 1);

    if (siloIndex < 0 || siloIndex >= (int)ctx->siloVMs.size()) {
        returnErr(vm, dst, tzpl_errSiloOutOfRange, __func__);
        return;
    }
    auto& state = ctx->siloVMs[siloIndex];
    if (!state.vm) {
        returnErr(vm, dst, tzpl_errNodeNotFound, __func__);
        return;
    }

    // Compile against the silo's persistent incremental context (on the calling
    // NRT thread). Going through incCompiler -- not a one-shot compiler->compile --
    // means a function redefined by a later siloEval reuses its existing global
    // slot, so already-installed silo code picks up the new body.
    std::string source(code);
    ts::CompileResult compiled = state.incCompiler->compile(source, "<silo>");

    // The incremental compile left this thread's gCurrentVM null (its internal
    // endCurrent clears the compile context without restoring a VM). Unlike
    // siloLoad, siloEval is not awaited, so nothing re-establishes it; restore the
    // calling VM now, else the next op on this thread (e.g. a print, whose
    // wordToString dereferences gCurrentVM) segfaults on null.
    vm.makeCurrent();

    if (!compiled.success) {
        { std::ostringstream os;
          ts::printDiagnostics(compiled.errors, source, "<silo>", os, vm.errorOutput() == stderr);
          std::fputs(os.str().c_str(), vm.errorOutput()); }
        returnErr(vm, dst, tzpl_errInternal, __func__);
        return;
    }

    ts::CodeBlock* mainBlock = compiled.mainBlock;

    // Build the new code image off the audio thread; the RT swap is O(1).
    ts::CodeImage* newImage = buildSiloCodeImage(state.target);
    auto* result = new ts::CompileResult(std::move(compiled));  // for installData
    auto* installCmd = new SiloCodeSwapCmd(newImage, result);

    if (mainBlock) {
        auto* execCmd = new VMEventCmd(VMEventCmd::Custom, mainBlock);
        installCmd->next_ = execCmd;
        execCmd->next_ = nullptr;
    } else {
        installCmd->next_ = nullptr;
    }

    sendCmdListToSilo(eng, siloIndex, installCmd);

    returnErr(vm, dst, tzpl_errNone, __func__);
}

// fn siloLoad(siloIndex: Int, code: String) -> Future<String>
//
// Compiles `code` (the silo task module's definitions) on this NRT thread, queues
// the install onto the silo, and returns a Future that resolves to "" once the
// install has landed on the silo (or to an error message). Because the silo's
// command FIFO is ordered, awaiting this one handle also gates everything queued
// before it for that silo (its node graph + attachVM) -- so `prepare` returns
// just this handle. Unlike siloEval, the completion is awaitable (the async/await
// load barrier); like siloEval it runs the module's main block to install defs.
static void ffi_siloLoad(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx->engine;
    int siloIndex = static_cast<int>(vm.reg(argBase).i);
    const char* code = regString(vm, argBase + 1);

    // Result Future<String>, GC-rooted while in flight.
    auto& tu = ctx->nrtvm->vm.typeUniverse();
    ts::Type* strT = tu.types().stringType;
    ts::FutureType* futT = tu.futureType(strT);
    auto* future = ts::Future::create(futT, strT, 1);
    vm.registerExternalFuture(future);
    vm.reg(dst).o = future;

    // Resolve inline (we're on the script thread, main VM current + mutex held).
    auto resolveNow = [&](std::string const& err) {
        ts::Word w; w.o = new ts::StringObj(err);
        vm.resolveExternalFuture(future, &w, 1);
    };

    if (siloIndex < 0 || siloIndex >= (int)ctx->siloVMs.size()) {
        resolveNow("siloLoad: silo index out of range");
        return;
    }
    auto& state = ctx->siloVMs[siloIndex];
    if (!state.vm) { resolveNow("siloLoad: no VM attached to silo"); return; }

    // Compile the module on this NRT thread with the silo's rt-restricted target.
    // Inject the cross-VM actor delivery trampoline as a preamble so any silo
    // module can receive messages sent by name from the NRT side.
    std::string source =
        "import std.message.*;\n"
        "import std.messageEncoding.*;\n"
        "fn tzpl_actor_deliver(name Symbol, b Bytes) Void { sendByName(name, decode(b)); }\n"
        + std::string(code);
    // Compile against the silo's persistent incremental context so functions
    // redefined across successive loads reuse their global slots (see attachVM /
    // siloEval). The injected preamble is idempotent: after the first load it
    // simply redefines tzpl_actor_deliver to the same body (a no-op reused slot).
    ts::CompileResult compiled = state.incCompiler->compile(source, "<siloLoad>");
    // Restore the calling VM as current: the incremental compile left this
    // thread's gCurrentVM null. The success path is normally masked (the await
    // suspends and resume re-establishes it), but a compile error resolves the
    // future immediately, so the await does not suspend and the next op on this
    // thread would hit null.
    vm.makeCurrent();
    if (!compiled.success) {
        // Print the full diagnostics to the console (colorized) AND fold them
        // into the returned error string, so a GUI caller that only sees the
        // Future's value still gets the actual compile error rather than a
        // bare "compile error". The messages carry their own source-context
        // snippet, so the offending line is visible even though its number is
        // relative to the injected preamble (a few lines above the user code).
        { std::ostringstream os;
          ts::printDiagnostics(compiled.errors, source, "<siloLoad>", os, vm.errorOutput() == stderr);
          std::fputs(os.str().c_str(), vm.errorOutput()); }
        std::string msg = "siloLoad: compile error";
        for (auto& ln : ts::formatErrorsPlain(compiled.errors, source, "<siloLoad>"))
            { msg += "\n"; msg += ln; }
        resolveNow(msg);
        return;
    }

    // Record the module's start() entry (Void, no params) so siloStartAt can
    // call it later -- by global index, no re-resolution needed.
    state.startGlobalIndex = -1;
    state.deliverGlobalIndex = -1;
    for (auto& ef : compiled.exportedFunctions) {
        if (ef.name == "start" && ef.paramTypes.empty()) {
            state.startGlobalIndex = (int)ef.globalIndex;
        } else if (ef.name == "tzpl_actor_deliver") {
            state.deliverGlobalIndex = (int)ef.globalIndex;
        }
    }

    ts::CodeBlock* mainBlock = compiled.mainBlock;
    // Build the new code image off the audio thread; the RT swap is O(1).
    ts::CodeImage* newImage = buildSiloCodeImage(state.target);
    auto* result = new ts::CompileResult(std::move(compiled));  // for installData
    auto* installCmd = new SiloCodeSwapCmd(newImage, result);
    engine::Command* tail = installCmd;
    if (mainBlock) {
        auto* execCmd = new VMEventCmd(VMEventCmd::Custom, mainBlock);
        tail->next_ = execCmd;
        tail = execCmd;
    }
    auto* completeCmd = new SiloLoadCompleteCmd(ctx->nrtvm, future, "",
                                                std::this_thread::get_id());
    tail->next_ = completeCmd;
    completeCmd->next_ = nullptr;
    sendCmdListToSilo(eng, siloIndex, installCmd);

    // When audio is stopped, sendCmdListToSilo ran the install/main-block on the
    // SILO VM inline (makeCurrent(silo)), leaving the thread-local current VM
    // pointing at the silo. Restore the main VM before returning to its bytecode.
    vm.makeCurrent();
}

// fn siloStartAt(beat: Float, silos: [Int]) -> Void
//
// Broadcast a beat-scheduled call to each listed silo's start() at one common
// beat -- the synchronized downbeat after the load barrier. For each silo we
// compile a tiny "start();" block against its target (which resolves the start()
// global installed by siloLoad) and schedule it on TempoClock 0 at `beat`. When
// audio is running the calls fire sample-accurately on the RT thread at `beat`;
// when stopped they run immediately (no clock is advancing).
static void ffi_siloStartAt(ts::VM& vm, u16, u16, u16 argBase) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx->engine;
    double beat = vm.reg(argBase).f;
    ts::Obj* silosArr = vm.reg(argBase + 1).o;
    size_t n = ts::arraySize(silosArr);

    for (size_t k = 0; k < n; ++k) {
        int siloIndex = static_cast<int>(ts::arrayGetInt(silosArr, k));
        if (siloIndex < 0 || siloIndex >= (int)ctx->siloVMs.size()) continue;
        auto& state = ctx->siloVMs[siloIndex];
        if (!state.vm || state.startGlobalIndex < 0) {
            std::fprintf(vm.errorOutput(), "siloStartAt: silo %d has no start() entry\n", siloIndex);
            continue;
        }
        // NB: if a user bundle is already open on this thread, begin fails
        // with errCommandsQueuedButNotSent and the start command would join
        // the user's bundle -- pre-existing hazard, unchanged by the
        // silo-at-submit refactor.
        engine::begin(eng);
        engine::sendCommand(new SiloRunStartCmd(state.startGlobalIndex, state.vm));
        engine::sched(siloIndex, 0, beat, engine::schedBetterLateThanNever);
    }
    // When audio is stopped the scheduled start() ran inline on the silo VM
    // (makeCurrent(silo)); restore the main VM before returning to its bytecode.
    vm.makeCurrent();
}

// ---------------------------------------------------------------------------
// Signal taps (meters / scopes) -- engine level, no widget required.
//
// Creation and removal are ordinary bundled commands. Reads resolve two ways:
//
//   * From a silo's RT VM (gCurrentSilo is set) they go through that silo's
//     own RT tap table -- no lock, no map lookup, and no concurrency at all,
//     because the thread doing the reading is the thread that publishes the
//     values. That path sees only taps installed on THAT silo (silo 0 also
//     sees master taps); a tap belonging to another silo reads as absent.
//
//   * From the NRT VM they take the engine lock and see every tap.
//
// A tap's samples come from a single-producer/single-consumer FIFO, so each
// consumer needs its OWN tap. Sharing one tapID between, say, a silo script
// and a GUI scope is a data race, not merely a split stream.
// ---------------------------------------------------------------------------

// Largest drain a single tapSamples call can return. Sized so the staging
// buffer sits on the stack -- an RT caller must not touch the heap for it.
static constexpr int kMaxTapDrain = 4096;

// fn allocTapID() Int
// Process-unique tap id. Use this rather than inventing ids, so script taps
// can never collide with the ones ui widgets and the graph view allocate.
static void ffi_allocTapID(ts::VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = static_cast<i64>(engine::allocTapID(getEngine(vm)));
}

// Which VM is calling, for tap ownership. Taps the app creates for its own
// widgets go in untagged (tapOwnerHost) and are never swept by freeVmTaps.
// A silo VM's taps are keyed by SILO INDEX, so a siloLoad reload inherits its
// predecessor's taps rather than stranding them.
static void callerTapOwner(int& kind, int& silo) {
    if (engine::Silo* s = gCurrentSilo) {
        kind = engine::tapOwnerSiloVM;
        silo = s->index_;
    } else {
        kind = engine::tapOwnerNRTVM;
        silo = 0;
    }
}

// fn tapOutlet(node Int, outlet Int, tapID Int, mode Int) Int  -- bundled
static void ffi_tapOutlet(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto node = static_cast<engine::i64>(vm.reg(argBase).i);
    int outlet = static_cast<int>(vm.reg(argBase + 1).i);
    auto tapID = static_cast<engine::i64>(vm.reg(argBase + 2).i);
    int mode = static_cast<int>(vm.reg(argBase + 3).i);
    int ownerKind, ownerSilo;
    callerTapOwner(ownerKind, ownerSilo);
    returnErr(vm, dst,
              engine::tapOutlet(node, outlet, tapID, mode, ownerKind, ownerSilo),
              __func__);
}

// fn tapMaster(tapID Int, mode Int) Int  -- bundled; submit to silo 0
static void ffi_tapMaster(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    int mode = static_cast<int>(vm.reg(argBase + 1).i);
    int ownerKind, ownerSilo;
    callerTapOwner(ownerKind, ownerSilo);
    returnErr(vm, dst, engine::tapMaster(tapID, mode, ownerKind, ownerSilo),
              __func__);
}

// fn freeVmTaps() Int
// Remove every tap THIS VM created, and return how many. A silo VM frees its
// own silo's script taps; the main VM frees its own. Taps belonging to the
// app's meters and scopes are never touched. Housekeeping, not a per-block
// operation: it walks the tap registry and submits one bundle per silo.
static void ffi_freeVmTaps(ts::VM& vm, u16 dst, u16, u16) {
    int ownerKind, ownerSilo;
    callerTapOwner(ownerKind, ownerSilo);
    vm.reg(dst).i = engine::freeTapsByOwner(getEngine(vm), ownerKind, ownerSilo);
}

// fn freeAllTaps() Int
// Reset the world: remove EVERY tap regardless of owner, including the ones
// behind the app's meters and scopes (which will read silence until the code
// that made them runs again). A debugging escape hatch, not routine cleanup.
static void ffi_freeAllTaps(ts::VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = engine::freeTapsByOwner(getEngine(vm), engine::tapOwnerAny, 0);
}

// fn untap(tapID Int) Int  -- bundled
static void ffi_untap(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    returnErr(vm, dst, engine::untap(tapID), __func__);
}

// fn tapExists(tapID Int) Bool
static void ffi_tapExists(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    if (engine::Silo* s = gCurrentSilo) {
        vm.reg(dst).i = engine::rtTapExists(s, tapID) ? 1 : 0;
        return;
    }
    engine::Engine* e = getEngine(vm);
    vm.reg(dst).i = (e && engine::tapExists(e, tapID)) ? 1 : 0;
}

// fn tapPeak(tapID Int) Float
static void ffi_tapPeak(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    if (engine::Silo* s = gCurrentSilo) {
        vm.reg(dst).f = engine::rtTapPeak(s, tapID);
        return;
    }
    engine::Engine* e = getEngine(vm);
    vm.reg(dst).f = e ? engine::tapPeak(e, tapID) : 0.0;
}

// fn tapRms(tapID Int) Float
static void ffi_tapRms(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    if (engine::Silo* s = gCurrentSilo) {
        vm.reg(dst).f = engine::rtTapRms(s, tapID);
        return;
    }
    engine::Engine* e = getEngine(vm);
    vm.reg(dst).f = e ? engine::tapRms(e, tapID) : 0.0;
}

// fn tapChans(tapID Int) Int
// fn tapShape(tapID Int) [Int] -- the tapped outlet's dims (row-major,
// leading 1s dropped; [] for an unknown tap). NRT only.
static void ffi_tapShape(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    engine::Engine* e = getEngine(vm);
    tzpl_Shape sh = e ? engine::tapShape(e, tapID) : tzpl_Shape{{0, 0, 0, 0}};
    std::vector<i64> dims;
    if (sh.dims[0] != 0) {
        int r = std::max(1, tzpl::rank(sh));  // a scalar reads as [1]
        for (int d = TZPL_MAX_RANK - r; d < TZPL_MAX_RANK; ++d) dims.push_back(sh.dims[d]);
    }
    auto* arr = new ts::PodArray<i64>(vm.arrayType(vm.intType()));
    arr->v.assign(dims.begin(), dims.end());
    vm.reg(dst).o = arr;
}

static void ffi_tapChans(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    if (engine::Silo* s = gCurrentSilo) {
        vm.reg(dst).i = engine::rtTapChans(s, tapID);
        return;
    }
    engine::Engine* e = getEngine(vm);
    vm.reg(dst).i = e ? engine::tapChans(e, tapID) : 0;
}

// fn tapSamples(tapID Int, max Int) [Float]
// Interleaved frames of tapChans(tapID) channels. The count is clamped to a
// whole number of frames so repeated drains stay frame-aligned, and to
// kMaxTapDrain so the staging buffer can live on the stack.
static void ffi_tapSamples(ts::VM& vm, u16 dst, u16, u16 argBase) {
    auto tapID = static_cast<engine::i64>(vm.reg(argBase).i);
    int maxSamples = static_cast<int>(vm.reg(argBase + 1).i);
    maxSamples = std::min(std::max(maxSamples, 0), kMaxTapDrain);

    engine::Silo* s = gCurrentSilo;
    engine::Engine* e = s ? nullptr : getEngine(vm);

    int chans = s ? engine::rtTapChans(s, tapID)
                  : (e ? engine::tapChans(e, tapID) : 0);
    if (chans < 1) chans = 1;
    maxSamples -= maxSamples % chans;

    f32 buf[kMaxTapDrain];
    int n = 0;
    if (maxSamples > 0) {
        n = s ? engine::rtTapDrain(s, tapID, buf, maxSamples)
              : (e ? engine::tapDrain(e, tapID, buf, maxSamples) : 0);
    }

    auto* arr = new ts::PodArray<f64>(vm.arrayType(vm.floatType()));
    arr->v.reserve(n);
    for (int i = 0; i < n; ++i) arr->v.push_back(buf[i]);
    vm.reg(dst).o = arr;
}

// fn _scheduleTask(clock Int, handler Fn() Float) Int  -- silo-side primitive
//
// Adds a beat task to the CURRENT silo's scheduler (gCurrentSilo), scheduled at
// the current beat of `clock` so it fires on the next tick. `handler` is a
// fn() Float that returns the next beat-delta (<= 0 to stop). The `spawn`
// wrapper builds this handler around a coroutine. Runs on the silo VM (RT thread
// for live audio, or inline during start()). Returns a task id, or -1.
static void ffi_scheduleTask(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int clock = static_cast<int>(vm.reg(argBase).i);
    ts::Obj* handler = vm.reg(argBase + 1).o;
    engine::Silo* s = gCurrentSilo;
    if (!s || !s->taskSched_) { vm.reg(dst).i = -1; return; }
    int nclk = (int)s->tempoClocks_.size();
    int c = (clock >= 0 && clock < nclk) ? clock : 0;
    f64 beat = s->tempoClocks_[c].beatAtSample(s->sampleTime_);
    auto* sched = static_cast<SiloTaskScheduler*>(s->taskSched_);
    vm.reg(dst).i = static_cast<i64>(sched->addTask(clock, beat, handler));
}

// fn playNote(node Int, noteID Int, params [Float]) Int  -- silo-side, immediate
//
// Triggers a note on `node` of the CURRENT silo right now (the silo's sample
// time), straight on the RT thread -- no bundle, no allocation. Meant to be
// called from a spawned task. (The orchestration-layer noteOn queues a bundle
// command instead; this is the in-task version.)
static void ffi_playNote(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Silo* s = gCurrentSilo;
    if (!s) { vm.reg(dst).i = (i64)tzpl_errNodeNotFound; return; }
    i64 nodeID = vm.reg(argBase).i;
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);
    ts::Obj* arr = vm.reg(argBase + 2).o;
    int len = static_cast<int>(ts::arraySize(arr));
    if (len > 64) len = 64;
    engine::f32 params[64];
    for (int i = 0; i < len; ++i) params[i] = (engine::f32)ts::arrayGetFloat(arr, i);
    vm.reg(dst).i = (i64)engine::rtNoteOn(s, nodeID, noteID, len, params);
}

// fn releaseNote(node Int, noteID Int) Int  -- silo-side, immediate noteOff
static void ffi_releaseNote(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Silo* s = gCurrentSilo;
    if (!s) { vm.reg(dst).i = (i64)tzpl_errNodeNotFound; return; }
    i64 nodeID = vm.reg(argBase).i;
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);
    vm.reg(dst).i = (i64)engine::rtNoteOff(s, nodeID, noteID);
}

// fn setNoteParams(node Int, noteID Int, first Int, values [Float], rampTime Float) Int
// silo-side, immediate noteSetParams (parameter columns from `first`,
// stepped or ramped over rampTime seconds).
static void ffi_setNoteParams(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Silo* s = gCurrentSilo;
    if (!s) { vm.reg(dst).i = (i64)tzpl_errNodeNotFound; return; }
    i64 nodeID = vm.reg(argBase).i;
    int noteID = static_cast<int>(vm.reg(argBase + 1).i);
    int first = static_cast<int>(vm.reg(argBase + 2).i);
    ts::Obj* arr = vm.reg(argBase + 3).o;
    f64 ramp = vm.reg(argBase + 4).f;
    int len = static_cast<int>(ts::arraySize(arr));
    if (len > 64) len = 64;
    engine::f32 vals[64];
    for (int i = 0; i < len; ++i) vals[i] = (engine::f32)ts::arrayGetFloat(arr, i);
    vm.reg(dst).i = (i64)engine::rtNoteSetParams(s, nodeID, noteID, first, len, vals, ramp);
}

// fn readFile(path String) String  -- read a text file into a String.
//
// Returns the file's contents, or "" if it can't be opened. A host/NRT utility
// (file I/O is not RT-safe); handy for loading silo task code from a .x file:
//   await siloLoad(0, readFile("tasks/bass_task.x"))
static void ffi_readFile(ts::VM& vm, u16 dst, u16, u16 argBase) {
    const char* path = regString(vm, argBase);
    std::ifstream f(path);
    if (!f) {
        std::fprintf(vm.errorOutput(), "readFile: cannot open '%s'\n", path ? path : "(null)");
        vm.reg(dst).o = new ts::StringObj(std::string());
        return;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    vm.reg(dst).o = new ts::StringObj(ss.str());
}

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

// Build + dispatch a cross-VM actor message to a silo. `clock<0` => immediate;
// otherwise the DeliverActorMsgCmd is beat-scheduled on the silo's TempoClock
// slot `clock` and its decode+enqueue fires when that clock reaches `beat`.
static tzpl_SErr siloDeliverImpl(AppContext* ctx, int silo, ts::SymbolPtr name,
                                 ts::BytesObj* bytes, int clock, f64 beat,
                                 engine::SchedPolicy policy) {
    auto* eng = ctx ? ctx->engine : nullptr;
    if (!ctx || !eng || silo < 0 || silo >= (int)ctx->siloVMs.size())
        return tzpl_errSiloOutOfRange;
    auto& state = ctx->siloVMs[silo];
    if (!state.vm || state.deliverGlobalIndex < 0 || !bytes)
        return tzpl_errInternal;
    auto* deliverFn = static_cast<ts::CodeBlock*>(
        state.vm->global((u32)state.deliverGlobalIndex).p);
    auto* cmd = new DeliverActorMsgCmd(deliverFn, name,
                                       bytes->data.data(), bytes->data.size());
    cmd->clock_ = clock;
    cmd->beatTime_ = beat;
    cmd->schedPolicy_ = policy;
    sendCmdListToSilo(eng, silo, cmd);
    return tzpl_errNone;
}

// fn siloDeliverBytes(silo Int, name Symbol, b Bytes) Int  -- deliver now.
static void ffi_siloDeliverBytes(ts::VM& vm, u16 dst, u16, u16 argBase) {
    tzpl_SErr err = siloDeliverImpl(
        getAppContext(vm), static_cast<int>(vm.reg(argBase).i),
        vm.reg(argBase + 1).s, static_cast<ts::BytesObj*>(vm.reg(argBase + 2).o),
        /*clock=*/-1, /*beat=*/0.0, engine::schedImmediate);
    vm.makeCurrent();   // restore main VM if it ran inline (audio stopped)
    returnErr(vm, dst, err, __func__);
}

// fn siloDeliverBytesAt(silo Int, clock Int, beat Float, name Symbol, b Bytes) Int
// Beat-scheduled delivery: the message lands in the silo actor's mailbox when
// TempoClock `clock` reaches `beat` (sample-accurate), driven by the same
// late-bound queue engine commands use. schedBetterLateThanNever so a slightly
// late conductor message still plays rather than being dropped.
static void ffi_siloDeliverBytesAt(ts::VM& vm, u16 dst, u16, u16 argBase) {
    tzpl_SErr err = siloDeliverImpl(
        getAppContext(vm), static_cast<int>(vm.reg(argBase).i),
        vm.reg(argBase + 3).s, static_cast<ts::BytesObj*>(vm.reg(argBase + 4).o),
        static_cast<int>(vm.reg(argBase + 1).i), vm.reg(argBase + 2).f,
        engine::schedBetterLateThanNever);
    vm.makeCurrent();
    returnErr(vm, dst, err, __func__);
}

// fn _siloOutbox(targetSilo Int, name Symbol, b Bytes) Int  -- SILO RT side.
// Push an encoded actor message into this silo's outbox for the main NRT thread
// to forward. RT-safe: a by-value push into a pre-allocated lock-free ring.
// Returns errInternal (without enqueuing) for a payload over OutboxMsg::kMaxBytes;
// a full outbox ring also drops. Returns errNone on success.
static void ffi_siloOutbox(ts::VM& vm, u16 dst, u16, u16 argBase) {
    engine::Silo* s = gCurrentSilo;
    int target = static_cast<int>(vm.reg(argBase).i);
    ts::SymbolPtr name = vm.reg(argBase + 1).s;
    auto* bytes = static_cast<ts::BytesObj*>(vm.reg(argBase + 2).o);
    if (!s || !s->taskSched_ || !bytes) { vm.reg(dst).i = (i64)tzpl_errInternal; return; }
    auto* sched = static_cast<SiloTaskScheduler*>(s->taskSched_);
    OutboxMsg m;
    if (bytes->data.size() > sizeof(m.buf)) { vm.reg(dst).i = (i64)tzpl_errInternal; return; }
    m.targetSilo = target;
    m.name = name;
    m.len = static_cast<uint32_t>(bytes->data.size());
    std::memcpy(m.buf, bytes->data.data(), m.len);
    sched->outbox_.push(m);
    vm.reg(dst).i = (i64)tzpl_errNone;
}

// fn _pumpSiloOutboxes() Int  -- main NRT thread: drain every silo's outbox.
// A message bound for another silo (targetSilo >= 0) is forwarded to that silo's
// actor via the same beat-unaware path NRT->silo uses (the target silo decodes
// via its trampoline). A message bound for an NRT actor (targetSilo < 0) is
// stashed in ctx->nrtActorInbox for the lang actor server to decode + sendByName
// (decode must run as lang on this VM, which we cannot do here without clobbering
// the running frame). Returns the number routed (forwarded + stashed).
static void ffi_pumpSiloOutboxes(ts::VM& vm, u16 dst, u16, u16) {
    auto* ctx = getAppContext(vm);
    auto* eng = ctx ? ctx->engine : nullptr;
    int routed = 0;
    if (ctx && eng) {
        for (auto& state : ctx->siloVMs) {
            if (!state.taskSched) continue;
            auto* sched = static_cast<SiloTaskScheduler*>(state.taskSched);
            OutboxMsg m;
            while (sched->outbox_.pop(m)) {
                if (m.targetSilo < 0) {
                    // Bound for an NRT actor: hand off to the lang server.
                    AppContext::NrtActorMsg nm;
                    nm.name = m.name;
                    nm.bytes.assign(m.buf, m.buf + m.len);
                    ctx->nrtActorInbox.push_back(std::move(nm));
                    ++routed;
                    continue;
                }
                if (m.targetSilo >= (int)ctx->siloVMs.size()) continue;
                auto& tstate = ctx->siloVMs[(size_t)m.targetSilo];
                if (!tstate.vm || tstate.deliverGlobalIndex < 0) continue;
                auto* deliverFn = static_cast<ts::CodeBlock*>(
                    tstate.vm->global((u32)tstate.deliverGlobalIndex).p);
                auto* cmd = new DeliverActorMsgCmd(deliverFn, m.name, m.buf, m.len);
                sendCmdListToSilo(eng, m.targetSilo, cmd);
                ++routed;
            }
        }
    }
    vm.makeCurrent();
    vm.reg(dst).i = routed;
}

// fn _nrtActorMsgCount() Int -- number of silo->NRT messages waiting in the
// inbox (stashed by pumpSiloOutboxes). Main thread only.
static void ffi_nrtActorMsgCount(ts::VM& vm, u16 dst, u16, u16) {
    auto* ctx = getAppContext(vm);
    vm.reg(dst).i = ctx ? (i64)ctx->nrtActorInbox.size() : 0;
}

// fn _nrtActorMsgName() Symbol -- the destination actor name of the head
// silo->NRT message (peek, does not pop). Empty symbol if none.
static void ffi_nrtActorMsgName(ts::VM& vm, u16 dst, u16, u16) {
    auto* ctx = getAppContext(vm);
    ts::SymbolPtr name = (ctx && !ctx->nrtActorInbox.empty())
                             ? ctx->nrtActorInbox.front().name
                             : ts::intern("");
    vm.reg(dst).s = name;
}

// fn _nrtActorMsgTake() Bytes -- the encoded Msg of the head silo->NRT message,
// popping it. The lang server decodes this and sendByName's it to the actor named
// by _nrtActorMsgName(). Empty Bytes if none.
static void ffi_nrtActorMsgTake(ts::VM& vm, u16 dst, u16, u16) {
    auto* ctx = getAppContext(vm);
    if (ctx && !ctx->nrtActorInbox.empty()) {
        auto& front = ctx->nrtActorInbox.front();
        auto* b = new ts::BytesObj(front.bytes.data(), front.bytes.size());
        ctx->nrtActorInbox.pop_front();
        vm.reg(dst).o = b;
    } else {
        vm.reg(dst).o = new ts::BytesObj(nullptr, 0);
    }
}

// fn _sleepMs(ms Int) Void -- NRT only; used by the actor-server poll loop.
static void ffi_sleepMs(ts::VM& vm, u16 dst, u16, u16 argBase) {
    int ms = static_cast<int>(vm.reg(argBase).i);
    if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    vm.reg(dst).i = 0;
}

void registerAudioEngineFFI(ts::Compiler& compiler) {
    auto* Void   = compiler.voidType();
    auto* Int    = compiler.intType();
    auto* Float  = compiler.floatType();
    auto* Bool   = compiler.boolType();
    auto* String = compiler.stringType();
    auto* Symbol = compiler.symbolType();
    auto* Bytes  = compiler.bytesType();
    // ArrayType is forward-declared; we avoid including type_system.hpp
    // to prevent TLS-related link issues. The cast is safe because
    // ArrayType inherits from Type.
    ts::Type* FloatArray = reinterpret_cast<ts::Type*>(compiler.arrayType(Float));
    ts::Type* IntArray = reinterpret_cast<ts::Type*>(compiler.arrayType(Int));
    // Future<String>, returned by siloLoad for the async load barrier.
    ts::Type* FutureString = reinterpret_cast<ts::Type*>(compiler.futureType(String));
    // Fn() Float -- the silo task handler type (returns the next beat-delta).
    ts::Vec<ts::Type*> noArgs;
    ts::Type* FnFloat = reinterpret_cast<ts::Type*>(compiler.functionType(noArgs, Float));

    using R = void (*)(ts::VM&, u16, u16, u16);

    // Helper to reduce registration boilerplate.
    // All functions go into the "audio_engine_ffi" module namespace.
    // The script wrapper `bridge/modules/audio_engine.x` re-exports these as
    // `audio_engine.*` so users can write `import audio_engine.*;`.
    // pure=false for all (side-effecting), rtSafe varies. rtOnly marks the
    // silo-side primitives that need gCurrentSilo: calling one (or a wrapper
    // that transitively calls one, e.g. spawn) from NRT-compiled code is a
    // compile error instead of a silent runtime failure.
    auto reg = [&](const char* name, ts::Type* retType,
                   std::vector<ts::Type*> params, R fn, bool rtSafe = false,
                   bool rtOnly = false) {
        compiler.registerForeignModuleFunction("audio_engine_ffi", name, retType,
                                               std::move(params), fn,
                                               /*pure=*/false, rtSafe, rtOnly);
    };

    // Engine lifecycle
    reg("engineStart",      Void, {},              ffi_engineStart);
    reg("engineStop",       Void, {},              ffi_engineStop);
    reg("isAudioRunning",   Bool, {},              ffi_isAudioRunning);
    reg("getStreamTime",    Float, {},             ffi_getStreamTime);
    reg("masterGain",       Void, {Float},         ffi_masterGain);
    reg("safetyLimiter",    Void, {Bool},          ffi_safetyLimiter);
    reg("setFeedbackMode",  Void, {Int, Int},      ffi_setFeedbackMode);
    reg("inputChannels",    Int, {},               ffi_inputChannels);
    reg("panicSchedulers",  Int, {},               ffi_panicSchedulers);
    reg("wireDef",          String, {Int},         ffi_wireDef);
    reg("gainDef",          String, {Int},         ffi_gainDef);
    reg("wireDef",          String, {IntArray},    ffi_wireDefShape);
    reg("gainDef",          String, {IntArray},    ffi_gainDefShape);
    // NRT-render FFI is registered separately by the bridge::registerNRTRenderFFI
    // entry point (see bridge/include/tzpl_nrt_render.hpp). It defines:
    //   renderNRT(path, setup), renderNRT(path, duration, setup),
    //   isRenderDone(h), onRenderDone(h, cb),
    //   stopRender(h), stopRender(h, tail),
    //   endRender(), endRender(tail).

    // Plugin loading (NRT only)
    reg("loadPlugins",      Bool, {String},                ffi_loadPlugins);
    reg("loadPlugin",       Bool, {String, String},        ffi_loadPlugin);

    // Command bundling (rtSafe — these just queue commands via lock-free FIFO)
    reg("begin",            Int, {},               ffi_begin,         true);
    reg("go",               Int, {Int},            ffi_sched_immediate, true);
    reg("sched",            Int, {Int},            ffi_sched_immediate, true);
    reg("sched",            Int, {Int, Int, Float}, ffi_sched,        true);
    reg("schedPolicy",      Int, {Int, Int, Float, Int}, ffi_schedPolicy, true);
    reg("setTempo",         Int, {Int, Float},     ffi_setTempo,      true);
    reg("schedTempoChange", Int, {Int, Float, Float, Float}, ffi_schedTempoChange, true);
    reg("clockBeats",       Float, {Int},          ffi_clockBeats,    true);
    reg("clockTempo",       Float, {Int},          ffi_clockTempo,    true);

    // Node operations (rtSafe — queued via command bundling)
    reg("newNode",          Int, {String, Int},    ffi_newNode,       true);
    reg("newNode",          Int, {String, Int, IntArray}, ffi_newNodeArgs, true);
    {
        ts::Type* NameArray = reinterpret_cast<ts::Type*>(compiler.arrayType(String));
        reg("newNodeValues", Int, {String, Int, IntArray, NameArray, IntArray, FloatArray}, ffi_newNodeValues, true);
    }
    reg("freeNode",         Int, {Int},            ffi_freeNode,      true);
    reg("freeAllNodes",     Int, {},               ffi_freeAllNodes,  true);
    reg("freeAllCount",     Int, {Int},            ffi_freeAllCount,  true);
    reg("channelOffset",    Int, {Int},            ffi_channelOffset, true);

    // Buffers (bundled; loadBuffer reads the file at submit on the caller)
    // Signal taps. Creation/removal are bundled commands like any other edit;
    // the reads are RT-safe because a silo resolves them through its own tap
    // table (see the section comment above ffi_allocTapID).
    reg("allocTapID",       Int,   {},                    ffi_allocTapID,  true);
    reg("tapOutlet",        Int,   {Int, Int, Int, Int},  ffi_tapOutlet,   true);
    reg("tapMaster",        Int,   {Int, Int},            ffi_tapMaster,   true);
    reg("untap",            Int,   {Int},                 ffi_untap,       true);
    reg("freeVmTaps",       Int,   {},                    ffi_freeVmTaps,  true);
    reg("freeAllTaps",      Int,   {},                    ffi_freeAllTaps, true);
    reg("tapExists",        Bool,  {Int},                 ffi_tapExists,   true);
    reg("tapPeak",          Float, {Int},                 ffi_tapPeak,     true);
    reg("tapRms",           Float, {Int},                 ffi_tapRms,      true);
    reg("tapChans",         Int,   {Int},                 ffi_tapChans,    true);
    reg("tapShape",         IntArray, {Int},              ffi_tapShape);
    reg("tapSamples",       FloatArray, {Int, Int},       ffi_tapSamples,  true);

    reg("resizeBuffer",     Int, {Int, Int, Int, Int},    ffi_resizeBuffer, true);
    reg("loadBuffer",       Int, {Int, Int, String},      ffi_loadBuffer);
    reg("fillBuffer",       Int, {Int, Int, Int, FloatArray}, ffi_fillBuffer);
    {
        ts::Type* PathArray = reinterpret_cast<ts::Type*>(compiler.arrayType(String));
        reg("loadSampleBank", Int,
            {Int, Int, PathArray, IntArray, IntArray, IntArray, IntArray, IntArray,
             FloatArray, FloatArray},
            ffi_loadSampleBank);
    }

    // Connections (rtSafe)
    reg("connect",          Int, {Int, Int, Int, Int},             ffi_connect,          true);
    reg("connectX",         Int, {Int, Int, Int, Int, Float, Int}, ffi_connectX,         true);
    reg("disconnectInput",  Int, {Int, Int},                       ffi_disconnectInput,  true);
    reg("disconnectInputX", Int, {Int, Int, Float, Int},           ffi_disconnectInputX, true);
    reg("disconnectSource",  Int, {Int, Int, Int, Int},             ffi_disconnectSource,  true);
    reg("disconnectSourceX",Int, {Int, Int, Int, Int, Float, Int}, ffi_disconnectSourceX, true);
    reg("disconnectOutput", Int, {Int, Int},                       ffi_disconnectOutput, true);
    reg("disconnectNode",   Int, {Int},                            ffi_disconnectNode,   true);
    reg("reconnectOutput",  Int, {Int, Int, Int, Int, Float, Int}, ffi_reconnectOutput,  true);
    reg("replaceNode",      Int, {Int, Int, Float, Int},           ffi_replaceNode,      true);

    // Parameter control (rtSafe)
    reg("inputOp",          Int, {Int, Int, String, Int, Int, FloatArray, Float, Int, Int},
        ffi_inputOp, true);
    reg("inputOpBox",       Int, {Int, Int, String, IntArray, IntArray, FloatArray, Float, Int, Int},
        ffi_inputOpBox, true);
    reg("setSharedInput",   Int, {Int, Float},                  ffi_setSharedInput, true);
    reg("getSharedInput",   Float, {Int},                       ffi_getSharedInput, true);

    // Note / voice management (rtSafe)
    reg("noteOn",           Int, {Int, Int, FloatArray},  ffi_noteOn,       true);
    reg("noteOff",          Int, {Int, Int},              ffi_noteOff,      true);
    reg("allNotesOff",      Int, {Int},                   ffi_allNotesOff,  true);

    reg("noteSetParams",    Int, {Int, Int, Int, FloatArray}, ffi_noteSetParams, true);
    reg("noteSetParams",    Int, {Int, Int, Int, FloatArray, Float}, ffi_noteSetParamsRamp, true);

    // Introspection
    ts::Type* StringArray = reinterpret_cast<ts::Type*>(compiler.arrayType(String));
    reg("listSynthDefs",    StringArray, {},  ffi_listSynthDefs);
    reg("hasSynthDef",      Bool, {String},                 ffi_hasSynthDef);
    reg("defPortNames",     StringArray, {String, Bool},    ffi_defPortNames);
    reg("defPortData",      FloatArray, {String, Bool},     ffi_defPortData);
    reg("defPortData",      FloatArray, {String, Bool, IntArray}, ffi_defPortDataArgs);
    reg("defArgNames",      StringArray, {String},          ffi_defArgNames);
    reg("defNoteParamNames", StringArray, {String},         ffi_defNoteParamNames);
    reg("defNoteParamData", FloatArray, {String},           ffi_defNoteParamData);
    reg("defArgDefaults",   IntArray, {String},             ffi_defArgDefaults);

    // Graph defs (subgraph nodes); graphdef.x is the front end.
    reg("defineGraphRaw",   Int, {String, StringArray, IntArray, IntArray, FloatArray,
                                  StringArray, IntArray, FloatArray, StringArray, IntArray,
                                  StringArray, StringArray, IntArray, IntArray},
                                                            ffi_defineGraphRaw);
    reg("defineGraphRaw",   Int, {String, StringArray, IntArray, IntArray, FloatArray,
                                  StringArray, IntArray, FloatArray, StringArray, IntArray,
                                  StringArray, StringArray, IntArray, IntArray,
                                  StringArray, IntArray, StringArray, IntArray},
                                                            ffi_defineGraphRawStores);
    reg("graphDefError",    String, {},                     ffi_graphDefError);

    // Silo VM management (NRT only)
    reg("attachVM",         Int, {Int},            ffi_attachVM);
    reg("detachVM",         Int, {Int},            ffi_detachVM);
    reg("siloEval",         Int, {Int, String},    ffi_siloEval);
    reg("siloLoad",         FutureString, {Int, String}, ffi_siloLoad);
    reg("siloStartAt",      Void, {Float, IntArray},      ffi_siloStartAt);
    reg("siloDeliverBytes",   Int, {Int, Symbol, Bytes},              ffi_siloDeliverBytes);
    reg("siloDeliverBytesAt", Int, {Int, Int, Float, Symbol, Bytes},  ffi_siloDeliverBytesAt);
    reg("siloOutbox",         Int,  {Int, Symbol, Bytes},             ffi_siloOutbox, true, /*rtOnly=*/true);
    reg("pumpSiloOutboxes",   Int,  {},                               ffi_pumpSiloOutboxes);
    reg("nrtActorMsgCount",   Int,    {},                             ffi_nrtActorMsgCount);
    reg("nrtActorMsgName",    Symbol, {},                             ffi_nrtActorMsgName);
    reg("nrtActorMsgTake",    Bytes,  {},                             ffi_nrtActorMsgTake);
    reg("sleepMs",            Void, {Int},                            ffi_sleepMs);
    reg("readFile",         String, {String},             ffi_readFile);
    reg("scheduleTask",     Int,  {Int, FnFloat},         ffi_scheduleTask, true, /*rtOnly=*/true);
    reg("playNote",         Int,  {Int, Int, FloatArray}, ffi_playNote,     true, /*rtOnly=*/true);
    reg("releaseNote",      Int,  {Int, Int},             ffi_releaseNote,  true, /*rtOnly=*/true);
    reg("setNoteParams",    Int,  {Int, Int, Int, FloatArray, Float}, ffi_setNoteParams,
        true, /*rtOnly=*/true);

    // Enum constants (SchedPolicy, FadeCurve, Err, Enable) are defined
    // in the Tzopilotl module: bridge/modules/audio_engine.x
    // The foreign functions above merge into that module, so
    // `import audio_engine.*;` gives access to both enums and functions.
}

void setAppContextOnVM(void* vm_ptr, AppContext* ctx) {
    auto* vm = static_cast<ts::VM*>(vm_ptr);
    vm->setUserData(ctx);
}

int panicClearSchedulers(AppContext& ctx) {
    // NRT tempo scheduler: player coroutines, sched() callbacks, pending
    // tempo changes. Its own mutex serializes against the scheduler thread.
    int dropped = 0;
    if (ctx.tempoScheduler) dropped = ctx.tempoScheduler->clearAll();

    // Per silo: pending beat-scheduled bundles + the silo task scheduler.
    if (ctx.engine) {
        int n = engine::numSilos(ctx.engine);
        for (int i = 0; i < n; ++i) {
            engine::begin(ctx.engine);
            engine::clearSched();
            engine::sendCommand(new ClearSiloTasksCmd{});
            engine::go(i);
        }
    }
    return dropped;
}

} // namespace bridge
