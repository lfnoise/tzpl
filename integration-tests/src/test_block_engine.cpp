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
//  test_block_engine.cpp
//
//  The block engine (devplans/BLOCK_ENGINE_PLAN.md §3.7), driven offline
//  with hand-written v3 test plugins. Every check compares sample by sample
//  against a closed form. Sample rate 1000 Hz at 60 BPM, so beat b on clock
//  0 is sample 1000 b and fractional event times are easy to state.
//
//  Usage: test_block_engine [--verbose]
//

#include "tzpl_client_interface.hpp"
#include "tzpl_engine.hpp"
#include "tzpl_node.hpp"
#include "tzpl_subgraph.hpp"
#include "tzpl_test_plugins.hpp"

#include <cmath>
#include <cstring>
#include <functional>
#include <print>
#include <string>
#include <vector>

using namespace engine;

namespace {

int gFailures = 0;
int gChecks = 0;
bool gVerbose = false;
std::string gCase;

void fail(std::string const& msg) {
    ++gFailures;
    std::println("FAIL [{}] {}", gCase, msg);
}

void check(bool ok, std::string const& msg) {
    ++gChecks;
    if (!ok) fail(msg);
}

// Compare a recording against expected(k) for k in [from, to).
void checkSeries(std::vector<f32> const& got, int from, int to,
                 std::function<f64(int)> const& expected, f64 tol, std::string const& what) {
    ++gChecks;
    if ((int)got.size() < to) {
        fail(std::format("{}: only {} samples recorded, need {}", what, got.size(), to));
        return;
    }
    int bad = 0;
    for (int k = from; k < to; ++k) {
        f64 want = expected(k);
        if (!(std::fabs(got[k] - want) <= tol)) {
            if (bad < 5) fail(std::format("{}: sample {} = {} want {}", what, k, got[k], want));
            ++bad;
        }
    }
    if (bad > 5) fail(std::format("{}: {} bad samples in all", what, bad));
}

struct Rig {
    Engine* e = nullptr;
    int frames;
    int chans;
    i64 rendered = 0;
    std::vector<f32> out; // interleaved device output

    Rig(int blockSize, int deviceFrames, int numSilos = 1, int numChans = 2)
        : frames(deviceFrames), chans(numChans)
    {
        EngineConfig cfg;
        cfg.numSilos = numSilos;
        cfg.blockSize = blockSize;
        AudioStreamParameters asp{};
        asp.deviceName = "nrt";
        asp.channels = numChans;
        asp.bufferFrames = deviceFrames;
        asp.sampleRate = 1000.;
        e = newEngineNRT(cfg, asp);
        safetyLimiter(e, kOff);
        recordings.clear();
        vtestResets.clear();
        createCounterNode(e);
        createVoicedTestNode(e);
        createVoicedArgsTestNode(e);
        createPassArgsNode(e);
    }
    ~Rig() { freeEngine(e); }

    // Render whole device buffers until at least `total` samples exist.
    void renderTo(i64 total) {
        std::vector<f32> buf((size_t)frames * chans);
        while (rendered < total) {
            renderNRTBlock(e, buf.data());
            out.insert(out.end(), buf.begin(), buf.end());
            rendered += frames;
        }
    }

    f32 outAt(int frame, int ch) const { return out[(size_t)frame * chans + ch]; }

    tzpl_SErr now(std::function<void()> const& build, int silo = 0) {
        begin(e);
        build();
        return go(silo);
    }
    // A bundle at fractional sample time t (beat t / 1000 on clock 0).
    tzpl_SErr at(f64 t, std::function<void()> const& build, int silo = 0) {
        begin(e);
        build();
        return sched(silo, 0, t / 1000., schedBetterLateThanNever);
    }
};

std::vector<f32> const& rec(char const* name, int ch = 0) {
    static std::vector<f32> empty;
    auto it = recordings.find(name);
    if (it == recordings.end() || ch >= (int)it->second.size()) return empty;
    return it->second[ch];
}

// The Audio Out port, and a rec node pulled into the graph through it.
constexpr PortAddr kOut{0, 0};

void addRec(Rig& r, char const* name, tzpl_Shape shape, i64 id) {
    createRecNode(r.e, name, shape);
    r.now([&] {
        newNode(name, id);
        connect({id, 0}, kOut);
    });
}

void addPass(Rig& r, char const* name, tzpl_Shape shape, i64 id) {
    createPassNode(r.e, name, shape);
    r.now([&] { newNode(name, id); });
}

void setAll(i64 id, int port, std::vector<f64> const& v, f64 ramp = 0.,
            FadeCurve curve = fadeLinear) {
    setInput(PortAddr{id, port}, Region::all(), std::span<f64 const>(v), ramp, curve);
}

// ---------------------------------------------------------------------------

// tzpl_Shape carries its rank: a 1 x 3 matrix and a row of 3 share dims but
// are different shapes.
void testShapes() {
    gCase = "shapes";
    check(tzpl::rank(tzpl::shapeScalar()) == 0, "scalar rank 0");
    check(tzpl::rank(tzpl::shapeRow(3)) == 1, "row rank 1");
    check(tzpl::rank(tzpl::shapeMatrix(1, 3)) == 2, "1x3 matrix rank 2");
    check(tzpl::rank(tzpl::shapeCuboid(2, 1, 1)) == 3, "cuboid rank 3");
    check(!(tzpl::shapeMatrix(1, 3) == tzpl::shapeRow(3)), "1x3 matrix != row 3");
    check(!(tzpl::shapeRow(1) == tzpl::shapeScalar()), "row 1 != scalar");
    check(tzpl::shapeChans(1) == tzpl::shapeScalar(), "one channel by count is a scalar");
    check(tzpl::broadcast(tzpl::shapeRow(3), tzpl::shapeMatrix(2, 1)) == tzpl::shapeMatrix(2, 3),
          "broadcast takes the larger rank");
    check(tzpl::shapeString(tzpl::shapeMatrix(1, 3)) == "1x3", "1x3 spelled at its rank");
    check(tzpl::validShape(tzpl::shapeMatrix(2, 3)), "2x3 valid");
    check(!tzpl::validShape(tzpl_Shape{{1, 1, 2, 3}, 1}), "dim outside the rank refused");
    check(!tzpl::validShape(tzpl_Shape{{1, 1, 1, 1}, 5}), "rank over the maximum refused");
}

// Every audio thread flushes subnormals to zero (M9): here the NRT renderer,
// which runs silo 0 on the calling thread.
void testDenormals() {
    gCase = "denormals";
    volatile float a = 1e-30f, b = 1e-10f;
    check(a * b != 0.f, "subnormal results before any block (default FP mode)");
    Rig r(64, 64);
    r.renderTo(64);
    check(a * b == 0.f, "subnormal results flush to zero on an audio thread");
}

void testBlockSizes() {
    for (int block : {1, 4, 64, 256}) {
        for (int dev : {37, 64, 100}) {
            gCase = std::format("block {} device {}", block, dev);
            Rig r(block, dev);
            addRec(r, "rec", tzpl::shapeRow(1), 10);
            r.now([&] { newNode("counter", 11); connect({11, 0}, {10, 0}); });
            r.renderTo(700);
            checkSeries(rec("rec"), 0, 600, [](int k) { return k; }, 0., "counter");
            // The rec node is on Audio Out (fan-in of one), output 0.
            bool zero = true;
            for (f32 x : r.out) zero = zero && x == 0.f;
            check(zero, "Audio Out carries the rec node's zero output");
        }
    }
}

void testStartFree() {
    for (int block : {4, 64, 256}) {
        gCase = std::format("start/free block {}", block);
        Rig r(block, 100);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        // Starts at 17.3 -> first sample 18; freed at 150 -> zero from 150.
        r.at(17.3, [&] { newNode("counter", 11); connect({11, 0}, {10, 0}); });
        r.at(150., [&] { freeNode(11); });
        r.renderTo(400);
        checkSeries(rec("rec"), 0, 400, [](int k) {
            return k < 18 || k >= 150 ? 0. : (f64)(k - 18);
        }, 0., "counter start 17.3, free 150");
    }
}

void testStages() {
    for (int block : {1, 64, 256}) {
        gCase = std::format("stages block {}", block);
        Rig r(block, 100);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        addPass(r, "p4", tzpl::shapeRow(4), 11);
        r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1.}); });
        // ch0: step to 2 at 30.
        r.at(30., [&] { setInput(PortAddr{11, 0}, Region::element(0), std::vector<f64>{2.}); });
        // ch1: ramp 1 -> 5 starting at 10.5 over 0.04 s (40 samples).
        r.at(10.5, [&] { setInput(PortAddr{11, 0}, Region::element(1), std::vector<f64>{5.}, 0.04); });
        // ch2: impulse 9 at 40.
        r.at(40., [&] { impulseInput(PortAddr{11, 0}, Region::element(2), std::vector<f64>{9.}); });
        // ch3: ramp 1 -> 3 at 20, interrupted at 40 by a ramp to 0 over 20.
        r.at(20., [&] { setInput(PortAddr{11, 0}, Region::element(3), std::vector<f64>{3.}, 0.04); });
        r.at(40., [&] { setInput(PortAddr{11, 0}, Region::element(3), std::vector<f64>{0.}, 0.02); });
        r.renderTo(400);
        checkSeries(rec("rec", 0), 0, 400, [](int k) { return k < 30 ? 1. : 2.; }, 0., "step at 30");
        checkSeries(rec("rec", 1), 0, 400, [](int k) {
            return 1. + 4. * fadePosition(k, 10.5, 40);
        }, 1e-6, "ramp at 10.5");
        checkSeries(rec("rec", 2), 0, 400, [](int k) { return k == 40 ? 9. : 1.; }, 0., "impulse at 40");
        checkSeries(rec("rec", 3), 0, 400, [](int k) {
            f64 mid = 1. + 2. * fadePosition(40, 20, 40);
            if (k < 40) return 1. + 2. * fadePosition(k, 20, 40);
            return mid + (0. - mid) * fadePosition(k, 40, 20);
        }, 1e-6, "ramp interrupted by a ramp");

        // Constness: after the changes settle every channel is constant.
        Node* p = r.e->silos_[0].nrt_getNode(11);
        for (int c = 0; c < 4; ++c)
            check(p->ins[0].isConst_[c] == 1, std::format("ch {} constant once settled", c));
    }
}

void testRegions() {
    gCase = "regions";
    Rig r(64, 64);
    addRec(r, "rec", tzpl::shapeMatrix(2, 3), 10);
    addPass(r, "p23", tzpl::shapeMatrix(2, 3), 11);
    r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1., 2., 3., 4., 5., 6.}); });
    u32 off[4] = {0, 0, 1, 1}, ext[4] = {1, 1, 1, 2};   // row 1, cols 1..2
    r.at(10., [&] { setInput(PortAddr{11, 0}, Region::boxed(off, ext), std::vector<f64>{-1.}); });
    r.renderTo(128);
    f64 base[6] = {1, 2, 3, 4, 5, 6};
    for (int c = 0; c < 6; ++c) {
        bool inBox = c == 4 || c == 5;
        checkSeries(rec("rec", c), 0, 128, [&](int k) {
            return inBox && k >= 10 ? -1. : base[c];
        }, 0., std::format("box element {}", c));
    }
    // A region outside the shape aborts the bundle.
    u32 off2[4] = {0, 0, 1, 2}, ext2[4] = {1, 1, 1, 2};
    check(r.now([&] { setInput(PortAddr{11, 0}, Region::boxed(off2, ext2), std::vector<f64>{0.}); })
          == tzpl_errRegionOutOfRange, "out-of-range region refused");
}

void testBroadcast() {
    gCase = "broadcast {3}->{6}";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(6), 10);
        addPass(r, "p3", tzpl::shapeRow(3), 11);
        r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1., 2., 3.}); });
        r.renderTo(64);
        for (int c = 0; c < 6; ++c)
            checkSeries(rec("rec", c), 0, 64, [&](int) { return 1. + c % 3; }, 0., std::format("ch {}", c));
    }
    gCase = "broadcast {2,3}->{4,3}";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeMatrix(4, 3), 10);
        addPass(r, "p23", tzpl::shapeMatrix(2, 3), 11);
        r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1., 2., 3., 4., 5., 6.}); });
        r.renderTo(64);
        for (int c = 0; c < 12; ++c)
            checkSeries(rec("rec", c), 0, 64, [&](int) { return 1. + c % 6; }, 0., std::format("ch {}", c));
    }
    gCase = "fold {8}->{2}";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(2), 10);
        addPass(r, "p8", tzpl::shapeRow(8), 11);
        r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1., 2., 3., 4., 5., 6., 7., 8.}); });
        r.renderTo(64);
        checkSeries(rec("rec", 0), 0, 64, [](int) { return 1. + 3. + 5. + 7.; }, 0., "even sum");
        checkSeries(rec("rec", 1), 0, 64, [](int) { return 2. + 4. + 6. + 8.; }, 0., "odd sum");
    }
    gCase = "fold {3}->{2}";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(2), 10);
        addPass(r, "p3", tzpl::shapeRow(3), 11);
        r.now([&] { connect({11, 0}, {10, 0}); setAll(11, 0, {1., 2., 3.}); });
        r.renderTo(64);
        checkSeries(rec("rec", 0), 0, 64, [](int) { return 1. + 3.; }, 0., "ch 0");
        checkSeries(rec("rec", 1), 0, 64, [](int) { return 2.; }, 0., "ch 1");
    }
}

template <typename F>
f64 curveOf(f64 x, f64 a, f64 b) { return F::fade(x, a, b); }

void testXFades() {
    struct C { FadeCurve curve; f64 (*f)(f64, f64, f64); char const* name; };
    C curves[] = {
        {fadeLinear, curveOf<LinearFade<f64>>, "linear"},
        {fadeExponential, curveOf<ExponentialFade<f64>>, "exponential"},
        {fadeSmoothstep, curveOf<SmoothStepFade<f64>>, "smoothstep"},
        {fadeEqualPower, curveOf<EqPowFade<f64>>, "equal power"},
        {fadeOutIn, curveOf<OutInFade<f64>>, "out-in"},
        {fadeEaseInCubic, curveOf<EaseInCubicFade<f64>>, "ease in cubic"},
        {fadeEaseOutCubic, curveOf<EaseOutCubicFade<f64>>, "ease out cubic"},
    };
    for (C const& cv : curves) {
        gCase = std::format("xfade {}", cv.name);
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] { setAll(11, 0, {1.}); setAll(12, 0, {2.}); connect({11, 0}, {10, 0}); });
        // A -> B over 0.1 s from 30.25.
        r.at(30.25, [&] { reconnectOutput({11, 0}, {12, 0}, 0.1, cv.curve); });
        r.renderTo(300);
        checkSeries(rec("rec"), 0, 300, [&](int k) {
            return cv.f(fadePosition(k, 30.25, 100), 1., 2.);
        }, 1e-5, "A->B");
        check(r.e->silos_[0].nrt_getNode(12)->outs[0].dstList_ != nullptr
              && r.e->silos_[0].nrt_getNode(12)->outs[0].dstList_->node_->nodeID == 10,
              "fader retired, B feeds rec directly");
    }

    gCase = "nested xfades";
    {
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        addPass(r, "pc", tzpl::shapeRow(1), 13);
        addPass(r, "pd", tzpl::shapeRow(1), 14);
        r.now([&] {
            setAll(11, 0, {1.}); setAll(12, 0, {2.}); setAll(13, 0, {4.}); setAll(14, 0, {8.});
            connect({11, 0}, {10, 0});
        });
        // A->B from 20 over 100; halfway, B->C from 70 over 100; then C->D
        // from 120 over 100: three and four sources audible at once.
        r.at(20., [&] { replaceNode(11, 12, 0.1, fadeLinear); });
        r.at(70., [&] { replaceNode(12, 13, 0.1, fadeLinear); });
        r.at(120., [&] { replaceNode(13, 14, 0.1, fadeLinear); });
        r.renderTo(500);
        auto lin = [](f64 x, f64 a, f64 b) { return a + x * (b - a); };
        checkSeries(rec("rec"), 0, 500, [&](int k) {
            f64 x1 = fadePosition(k, 20, 100), x2 = fadePosition(k, 70, 100),
                x3 = fadePosition(k, 120, 100);
            return lin(x1, 1., lin(x2, 2., lin(x3, 4., 8.)));
        }, 1e-5, "A->B->C->D");
        // Every fader retired: D feeds rec directly.
        Node* d = r.e->silos_[0].nrt_getNode(14);
        check(d->outs[0].dstList_ && d->outs[0].dstList_->node_->nodeID == 10
              && !d->outs[0].dstList_->next_, "all faders retired, D feeds rec directly");
    }

    gCase = "setInputX on a connected input";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        r.now([&] { setAll(11, 0, {1.}); connect({11, 0}, {10, 0}); });
        r.at(5.5, [&] { setInputX(PortAddr{10, 0}, Region::all(), std::vector<f64>{3.}, 0.05); });
        r.renderTo(200);
        checkSeries(rec("rec"), 0, 200, [](int k) {
            return 1. + 2. * fadePosition(k, 5.5, 50);
        }, 1e-5, "signal -> constant");
        check(r.e->silos_[0].nrt_getNode(10)->ins[0].srcPort_ == nullptr,
              "input left unconnected, holding the constant");
    }

    // Fan-in: a hidden mixer feeding an inlet is a source like any other.
    // A fade on the inlet takes the mixer over (detaching it from the
    // inlet); when the fade ends the mixer feeds nothing and retires,
    // releasing every source it summed.
    auto unfed = [](Rig& r, i64 id) {
        return r.e->silos_[0].nrt_getNode(id)->outs[0].dstList_ == nullptr;
    };

    gCase = "setInputX on a fan-in input";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] {
            setAll(11, 0, {1.}); setAll(12, 0, {2.});
            connect({11, 0}, {10, 0}); connect({12, 0}, {10, 0});
        });
        r.at(5.5, [&] { setInputX(PortAddr{10, 0}, Region::all(), std::vector<f64>{7.}, 0.05); });
        r.renderTo(200);
        checkSeries(rec("rec"), 0, 200, [](int k) {
            return 3. + 4. * fadePosition(k, 5.5, 50);
        }, 1e-5, "summed signal -> constant");
        InPort const& in = r.e->silos_[0].nrt_getNode(10)->ins[0];
        check(in.srcPort_ == nullptr && in.mixerNode_ == nullptr,
              "input left unconnected, holding the constant");
        check(unfed(r, 11) && unfed(r, 12), "mixer retired with the fade, sources released");
    }

    gCase = "disconnectInput faded on a fan-in input";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] {
            setAll(11, 0, {1.}); setAll(12, 0, {2.}); setAll(10, 0, {0.5});
            connect({11, 0}, {10, 0}); connect({12, 0}, {10, 0});
        });
        // Used to cut the mixer at once and "fade" held value to held value.
        r.at(20., [&] { disconnectInput({10, 0}, 0.1); });
        r.renderTo(300);
        checkSeries(rec("rec"), 0, 300, [](int k) {
            return 3. + (0.5 - 3.) * fadePosition(k, 20, 100);
        }, 1e-5, "summed signal fades to the held value");
        check(unfed(r, 11) && unfed(r, 12), "mixer retired with the fade, sources released");
    }

    gCase = "source joins a fading input";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] { setAll(11, 0, {1.}); setAll(12, 0, {2.}); connect({11, 0}, {10, 0}); });
        r.at(10., [&] { setInputX(PortAddr{10, 0}, Region::all(), std::vector<f64>{5.}, 0.1); });
        // A new mixer forms with the fader and B as its sources.
        r.at(40., [&] { connect({12, 0}, {10, 0}); });
        r.renderTo(400);
        checkSeries(rec("rec"), 0, 110, [](int k) {
            return 1. + 4. * fadePosition(k, 10, 100) + (k >= 40 ? 2. : 0.);
        }, 1e-5, "fade plus the joined source");
        // The fader retires into its mixer slot, which holds the faded-to
        // value: no step at the fade's end, then B plus 5.
        checkSeries(rec("rec"), 110, 400, [](int) { return 7.; }, 1e-5, "B plus the held value after the fade");
        check(unfed(r, 11), "A released when the fade ended");
    }

    gCase = "fade to a constant nested in a later fade";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        r.now([&] { setAll(11, 0, {1.}); connect({11, 0}, {10, 0}); });
        // A -> 5 from 10 over 100; at 50, -> 9 over 200. The first fade ends
        // (and retires) inside the second, whose start side must hold 5.
        r.at(10., [&] { setInputX(PortAddr{10, 0}, Region::all(), std::vector<f64>{5.}, 0.1); });
        r.at(50., [&] { setInputX(PortAddr{10, 0}, Region::all(), std::vector<f64>{9.}, 0.2); });
        r.renderTo(400);
        checkSeries(rec("rec"), 0, 400, [](int k) {
            f64 a = 1. + 4. * fadePosition(k, 10, 100);
            return a + (9. - a) * fadePosition(k, 50, 200);
        }, 1e-5, "A -> 5 inside -> 9");
        check(unfed(r, 11), "both faders retired, A released");
        check(r.e->silos_[0].nrt_getNode(10)->ins[0].srcPort_ == nullptr,
              "input left unconnected, holding 9");
    }

    gCase = "inlet cut while a fade runs into its mixer";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] { setAll(11, 0, {1.}); setAll(12, 0, {2.}); connect({11, 0}, {10, 0}); });
        r.at(10., [&] { connect({12, 0}, {10, 0}, 0.1); });   // B fades into a slot
        r.at(30., [&] { disconnectInput({10, 0}); });         // cut mid-fade
        r.renderTo(300);
        checkSeries(rec("rec"), 0, 300, [](int k) {
            return k < 30 ? 1. + 2. * fadePosition(k, 10, 100) : 0.;
        }, 1e-5, "fade in, then cut");
        check(unfed(r, 11) && unfed(r, 12), "mixer and its slot fader retired");
    }

    gCase = "freeing a fan-in destination";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] { connect({11, 0}, {10, 0}); connect({12, 0}, {10, 0}); });
        r.at(20., [&] { freeNode(10); });
        r.renderTo(200);
        check(unfed(r, 11) && unfed(r, 12), "mixer retired with its destination");
    }

    gCase = "scheduled cut";
    {
        Rig r(64, 64);
        addRec(r, "rec", tzpl::shapeRow(1), 10);
        addPass(r, "pa", tzpl::shapeRow(1), 11);
        addPass(r, "pb", tzpl::shapeRow(1), 12);
        r.now([&] { setAll(11, 0, {1.}); setAll(12, 0, {2.}); connect({11, 0}, {10, 0}); });
        r.at(37.5, [&] { reconnectOutput({11, 0}, {12, 0}); });
        r.at(90., [&] { disconnectInput({10, 0}); });
        r.renderTo(200);
        checkSeries(rec("rec"), 0, 200, [](int k) {
            return k < 38 ? 1. : k < 90 ? 2. : 0.;
        }, 0., "reconnect at 37.5, disconnect at 90");
    }
}

// Feedback between nodes (MF). An integrator patched through its own
// output: y = counter + y one sample late, so y[k] = k(k+1)/2, whatever the
// block and device sizes. In block mode the late input is a block late.
void testCycles() {
    for (int block : {64, 7}) {
        for (int dev : {64, 37}) {
            gCase = std::format("cycle sample mode block {} device {}", block, dev);
            Rig r(block, dev);
            createAddOpNode(r.e);
            addRec(r, "y", tzpl::shapeRow(2), 10);
            check(r.now([&] {
                newNode("counter", 11);
                newNode("+", 12);
                connect({11, 0}, {12, 0});
                connect({12, 0}, {12, 1});   // closes the cycle
                connect({12, 0}, {10, 0});
            }) == tzpl_errNone, "a self-connection is accepted");
            r.renderTo(400);
            checkSeries(rec("y"), 0, 300, [](int k) { return 0.5 * k * (k + 1); }, 0., "y = k + y[k-1]");
        }
    }
    {
        gCase = "cycle through two nodes";
        Rig r(64, 37);
        createAddOpNode(r.e);
        createPassNode(r.e, "p2", tzpl::shapeRow(2));
        addRec(r, "y", tzpl::shapeRow(2), 10);
        check(r.now([&] {
            newNode("counter", 11);
            newNode("+", 12);
            newNode("p2", 13);
            connect({11, 0}, {12, 0});
            connect({12, 0}, {13, 0});
            connect({13, 0}, {12, 1});
            connect({13, 0}, {10, 0});
        }) == tzpl_errNone, "a two-node cycle is accepted");
        r.renderTo(400);
        // the delay sits on one of the cycle's connections: either way the
        // loop is one sample long and p2 carries the integral
        auto const& y = rec("y");
        bool lagged = y.size() > 2 && y[1] == 0.f;
        checkSeries(y, 0, 300, [&](int k) { return lagged ? 0.5 * k * (k - 1) : 0.5 * k * (k + 1); }, 0.,
                    "integral through + and pass");
        // and it can be undone
        check(r.now([&] { disconnectInput({12, 1}); }) == tzpl_errNone, "disconnect the cycle");
        r.renderTo(500);
        checkSeries(y, 450, 500, [](int k) { return (f64)k; }, 0., "after disconnecting: the counter alone");
    }
    {
        gCase = "cycle block mode";
        Rig r(64, 64);
        feedbackMode(r.e, 0, FeedbackMode::block);
        createAddOpNode(r.e);
        addRec(r, "y", tzpl::shapeRow(2), 10);
        r.now([&] {
            newNode("counter", 11);
            newNode("+", 12);
            connect({11, 0}, {12, 0});
            connect({12, 0}, {12, 1});
            connect({12, 0}, {10, 0});
        });
        r.renderTo(400);
        std::vector<f64> want(400);
        for (int k = 0; k < 400; ++k) want[k] = k + (k >= 64 ? want[k - 64] : 0.);
        checkSeries(rec("y"), 0, 384, [&](int k) { return want[k]; }, 0., "y = k + y[k-64]");
    }
}

// Graph edits scheduled inside a block: the silo runs each part of the block
// under the graph as it stands then. Here A feeds B from 10 and B feeds A
// from 40 -- opposite sort orders, which no one ordering of the block
// satisfies -- and neither link may come out a sample (or a block) late.
void testEditOrders() {
    for (FeedbackMode mode : {FeedbackMode::sample, FeedbackMode::block}) {
        for (int dev : {64, 37}) {
            gCase = std::format("edits needing opposite orders, {} mode, device {}",
                                mode == FeedbackMode::sample ? "sample" : "block", dev);
            Rig r(64, dev);
            feedbackMode(r.e, 0, mode);
            addRec(r, "ya", tzpl::shapeRow(1), 20);
            addRec(r, "yb", tzpl::shapeRow(1), 21);
            addPass(r, "pa", tzpl::shapeRow(1), 12);
            addPass(r, "pb", tzpl::shapeRow(1), 13);
            r.now([&] {
                newNode("counter", 11);
                connect({11, 0}, {12, 0});
                connect({12, 0}, {20, 0});
                connect({13, 0}, {21, 0});
                setAll(13, 0, {-1.});
            });
            r.at(10., [&] { connect({12, 0}, {13, 0}); });
            r.at(40., [&] { disconnectInput({13, 0}); disconnectInput({12, 0}); connect({13, 0}, {12, 0}); });
            r.renderTo(200);
            checkSeries(rec("ya"), 0, 200, [](int k) { return k < 40 ? (f64)k : -1.; }, 0.,
                        "A: the counter, then B from 40");
            checkSeries(rec("yb"), 0, 200, [](int k) { return k >= 10 && k < 40 ? (f64)k : -1.; }, 0.,
                        "B: -1, then A from 10 to 40");
        }
    }

    // Audio Out reads its source's buffers directly. A second source
    // connected mid-block puts a fan-in mixer there, which runs only from
    // the edit: the samples before it still come from the first source.
    {
        gCase = "Audio Out fed mid-block";
        Rig r(64, 64);
        addPass(r, "pa", tzpl::shapeRow(1), 12);
        addPass(r, "pb", tzpl::shapeRow(1), 13);
        r.now([&] { setAll(12, 0, {0.25}); setAll(13, 0, {0.5}); connect({12, 0}, kOut); });
        r.at(30.5, [&] { connect({13, 0}, kOut); });
        r.renderTo(128);
        bool ok = true;
        for (int k = 0; k < 128; ++k)
            ok = ok && r.outAt(k, 0) == (k < 31 ? 0.25f : 0.75f) && r.outAt(k, 1) == r.outAt(k, 0);
        check(ok, std::format("0.25 to 31, then 0.75 on both channels; got {} at 0, {} at 40",
                              r.outAt(0, 0), r.outAt(40, 0)));
    }

    // An edit inside a cycle, mid-block: a pass node spliced into the loop
    // of "cycle through two nodes" keeps it one sample long, so the integral
    // carries straight through the edit.
    for (int block : {64, 7}) {
        gCase = std::format("scheduled edit inside a cycle, block {}", block);
        Rig r(block, 64);
        createAddOpNode(r.e);
        createPassNode(r.e, "p2", tzpl::shapeRow(2));
        addRec(r, "y", tzpl::shapeRow(2), 10);
        r.now([&] {
            newNode("counter", 11);
            newNode("+", 12);
            newNode("p2", 13);
            connect({11, 0}, {12, 0});
            connect({12, 0}, {13, 0});
            connect({13, 0}, {12, 1});
            connect({13, 0}, {10, 0});
        });
        r.at(100.5, [&] {
            newNode("p2", 14);
            connect({13, 0}, {14, 0});
            disconnectInput({12, 1});
            connect({14, 0}, {12, 1});
        });
        r.renderTo(300);
        auto const& y = rec("y");
        bool lagged = y.size() > 2 && y[1] == 0.f;
        checkSeries(y, 0, 300, [&](int k) { return lagged ? 0.5 * k * (k - 1) : 0.5 * k * (k + 1); }, 0.,
                    "integral through the edit at 100.5");
    }
}

void testVoices() {
    for (int block : {1, 64, 256}) {
        gCase = std::format("voices block {}", block);
        Rig r(block, 100);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        r.now([&] { newNode("vtest", 11); connect({11, 0}, {10, 0}); });
        f32 p100[1] = {100.f}, p7[1] = {7.f};
        r.at(20., [&] { noteOn(11, 1, 1, p100); });
        r.at(25.5, [&] { noteOn(11, 2, 1, p7); });
        r.at(50., [&] { noteOff(11, 1); });
        r.at(60., [&] {
            tzpl_ParamPair pp{0, 20.f};
            noteSetParams(11, 2, 1, &pp);
        });
        r.renderTo(300);
        // Voice 0 for note 1 at 20, voice 1 for note 2 at 26.
        checkSeries(rec("rec", 0), 0, 300, [](int k) {
            return k < 20 || k >= 50 ? 0. : 100. + (k - 20);
        }, 0., "voice 0");
        checkSeries(rec("rec", 1), 0, 300, [](int k) {
            if (k < 26) return 0.;
            return (k < 60 ? 7. : 20.) + (k - 26);
        }, 0., "voice 1");
        bool ok = vtestResets.size() == 2 && vtestResets[0].sample == 20 && vtestResets[0].voice == 0
                  && vtestResets[1].sample == 26 && vtestResets[1].voice == 1;
        check(ok, std::format("resetVoice at 20 (v0) and 26 (v1); got {} resets", vtestResets.size()));
    }
}

// newNode with a voice count: a node limited to fewer voices than its def
// was built for (devplans/DYNAMIC_SHAPE_STUDY.md, Tier 0).
void testVoiceLimit() {
    for (int limit : {1, 2, 4}) {
        gCase = std::format("voice limit {}", limit);
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        i64 args[1] = {limit};
        check(r.now([&] { newNode("vtest", 11, args); connect({11, 0}, {10, 0}); }) == tzpl_errNone,
              "newNode with a voice count");
        // Four notes, 10 samples apart, each still held when the next starts.
        f32 p[1] = {100.f};
        for (int k = 0; k < 4; ++k) r.at(20. + 10. * k, [&] { noteOn(11, k + 1, 1, p); });
        r.renderTo(300);
        check(vtestResets.size() == 4, std::format("four notes start, got {}", vtestResets.size()));
        bool within = true;
        for (auto const& v : vtestResets) within = within && v.voice < limit;
        check(within, "every note lands on a voice below the limit (stealing when full)");
        for (int v = 0; v < 4; ++v) {
            bool sounded = false;
            for (int k = 0; k < 300; ++k) sounded = sounded || rec("rec", v)[k] != 0.f;
            check(sounded == (v < limit), std::format("voice {} {}", v, v < limit ? "sounds" : "stays silent"));
        }
        if (limit == 4) {
            // the limit equal to the def's maximum is the default behaviour
            bool distinct = vtestResets.size() == 4;
            for (int a = 0; distinct && a < 4; ++a)
                for (int b = a + 1; b < 4; ++b) distinct = distinct && vtestResets[a].voice != vtestResets[b].voice;
            check(distinct, "four notes on four voices");
        }
    }
    {
        gCase = "voice limit errors";
        Rig r(64, 64);
        i64 zero[1] = {0}, five[1] = {5}, two[2] = {2, 2}, one[1] = {1};
        check(r.now([&] { newNode("vtest", 11, five); }) == tzpl_errResourceLimit, "more voices than the def has");
        check(r.now([&] { newNode("vtest", 11, zero); }) == tzpl_errResourceLimit, "zero voices");
        check(r.now([&] { newNode("vtest", 11, two); }) == tzpl_errNotImplemented, "a second argument");
        check(r.now([&] { newNode("counter", 11, one); }) == tzpl_errNotImplemented, "an argument for an unvoiced def");
        check(r.e->silos_[0].nrt_getNode(11) == nullptr, "a refused bundle makes no node");
        check(r.now([&] { newNode("vtest", 11, std::span<i64 const>{}); }) == tzpl_errNone, "no arguments is the plain form");
    }
}

// Init-only note parameters: a voiced def that describes its note
// parameters ("loadNoteParamDefs") marks some fixed for each note. noteOn
// gives them their value; a bundle whose noteSetParams changes one is
// refused whole, directly or through a voiced graph def.
void testInitNoteParams() {
    for (bool viaGraph : {false, true}) {
        gCase = viaGraph ? "init-only note params, graph def" : "init-only note params";
        Rig r(64, 100);
        createVoicedInitTestNode(r.e);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        char const* def = "vtestInit";
        if (viaGraph) {
            GraphDefDesc d;
            d.name = "vinit";
            d.nodes = {"vtestInit"};
            d.inlets = {{"notes", {{0, 0}}}};
            d.outlets = {{"out", 0, 0}};
            std::string msg;
            check(defineGraph(r.e, d, &msg) == tzpl_errNone, "defineGraph vinit: " + msg);
            def = "vinit";
        }
        DefDesc dd;
        check(getDefDesc(r.e, def, dd), "getDefDesc");
        bool described = dd.noteParams.size() == 3 && dd.noteParams[0].name == "gate"
            && dd.noteParams[1].name == "value" && dd.noteParams[1].initOnly
            && dd.noteParams[1].firstColumn == 1 && dd.noteParams[1].numColumns == 1
            && dd.noteParams[2].name == "level" && !dd.noteParams[2].initOnly
            && dd.noteParams[2].spec.init == 0.5;
        check(described, "the note parameters are described, value init-only");

        r.now([&] { newNode(def, 11); connect({11, 0}, {10, 0}); });
        f32 p[2] = {10.f, 0.25f};
        check(r.at(20., [&] { noteOn(11, 1, 2, p); }) == tzpl_errNone, "noteOn gives the init-only value");
        check(r.at(40., [&] { tzpl_ParamPair pp{1, 0.75f}; noteSetParams(11, 1, 1, &pp); }) == tzpl_errNone,
              "noteSetParams on a parameter that is not init-only");
        check(r.at(60., [&] { tzpl_ParamPair pp{0, 50.f}; noteSetParams(11, 1, 1, &pp); })
              == tzpl_errInitOnlyInput, "noteSetParams on the init-only parameter is refused");
        check(r.at(70., [&] {
                  tzpl_ParamPair lv{1, 0.f};
                  noteSetParams(11, 1, 1, &lv);
                  f32 both[2] = {50.f, 0.f};
                  noteSetParamRange(11, 1, 0, 2, both);
              }) == tzpl_errInitOnlyInput, "a range over it is refused, and the whole bundle with it");
        r.renderTo(200);
        checkSeries(rec("rec", 0), 0, 200, [](int k) {
            return k < 20 ? 0. : k < 40 ? 10.25 : 10.75;
        }, 1e-6, "the value holds for the note; the level changes");
        if (!viaGraph) {
            f32 one = 0.f;
            check(rtNoteSetParams(&r.e->silos_[0], 11, 1, 0, 1, &one) == tzpl_errInitOnlyInput,
                  "rtNoteSetParams refuses it too");
            check(rtNoteSetParams(&r.e->silos_[0], 11, 1, 1, 1, &one) == tzpl_errNone,
                  "rtNoteSetParams sets the other");
        }
    }
    {
        gCase = "undescribed note params";
        Rig r(64, 100);
        DefDesc dd;
        check(getDefDesc(r.e, "vtest", dd) && dd.voiced && dd.noteParams.empty(),
              "a voiced def without the description has none, and nothing is init-only");
    }
}

// Instantiation arguments: a def whose port shapes and state are sized by
// the integers given to newNode (devplans/DYNAMIC_SHAPE_ABI.md).
void testNodeArgs() {
    for (int chans : {1, 2, 5}) {
        gCase = std::format("node args: passN {} chans", chans);
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(chans), 10);
        int monoBefore = passNMonoInstances;
        i64 args[1] = {chans};
        check(r.now([&] { newNode("passN", 11, args); connect({11, 0}, {10, 0}); }) == tzpl_errNone,
              "newNode with a channel count");
        Node* n = r.e->silos_[0].nrt_getNode(11);
        check(n && n->ins[0].chans_ == chans && n->outs[0].chans_ == chans, "the node's ports have that many channels");
        check(n && tzpl::rank(n->outs[0].type_.shape) == 1, "a row");
        check(n && n->args_.size() == 2 && n->args_[0] == chans && n->args_[1] == 1,
              "the node records its arguments, defaults filled in");
        check((passNMonoInstances - monoBefore) == (chans == 1 ? 1 : 0), "alloc picks the body");
        std::vector<f64> v;
        for (int c = 0; c < chans; ++c) v.push_back(c + 1.);
        r.now([&] { setAll(11, 0, v); });
        r.renderTo(200);
        bool ok = true;
        for (int c = 0; c < chans; ++c) ok = ok && rec("rec", c)[150] == (f32)(c + 1);
        check(ok, "every channel passes through");
    }
    {
        gCase = "node args: defaults and shapes";
        Rig r(64, 64);
        check(r.now([&] { newNode("passN", 11); }) == tzpl_errNone, "no arguments");
        Node* n = r.e->silos_[0].nrt_getNode(11);
        check(n && n->outs[0].chans_ == 2 && n->args_.size() == 2 && n->args_[0] == 2,
              "a node made with no arguments has the defaults");
        i64 m[2] = {3, 4};
        check(r.now([&] { newNode("passN", 12, m); }) == tzpl_errNone, "two arguments");
        n = r.e->silos_[0].nrt_getNode(12);
        check(n && n->outs[0].chans_ == 12 && tzpl::rank(n->outs[0].type_.shape) == 2
              && n->outs[0].type_.shape.dims[2] == 4 && n->outs[0].type_.shape.dims[3] == 3,
              "a 4 x 3 matrix");
        // connections use the node's own shapes
        i64 three[1] = {3}, six[1] = {6};
        check(r.now([&] { newNode("passN", 13, three); newNode("passN", 14, six);
                          connect({13, 0}, {14, 0}); }) == tzpl_errNone, "3 channels broadcast into 6");
        r.renderTo(64);
        Node* a = r.e->silos_[0].nrt_getNode(13);
        Node* b = r.e->silos_[0].nrt_getNode(14);
        check(a && b && b->ins[0].chanPtrs_[4] == a->outs[0].bufs_[1], "by pointer, channel 4 from channel 1");

        i64 big[2] = {9, 8}, zero[1] = {0}, extra[3] = {1, 1, 1};
        check(r.now([&] { newNode("passN", 20, big); }) == tzpl_errResourceLimit, "the plugin refuses 9 x 8");
        check(r.now([&] { newNode("passN", 20, zero); }) == tzpl_errResourceLimit, "an argument below 1");
        check(r.now([&] { newNode("passN", 20, extra); }) == tzpl_errNotImplemented, "more arguments than the def takes");
        check(r.e->silos_[0].nrt_getNode(20) == nullptr, "a refused bundle makes no node");

        DefDesc d;
        check(getDefDesc(r.e, "passN", d) && d.args.size() == 2 && d.args[0].name == "chans"
              && d.args[0].init == 2 && d.args[1].name == "rows" && tzpl::chans(d.outs[0].type.shape) == 2,
              "the def describes its arguments and its default ports");
        check(getDefDesc(r.e, "passN", m, d) == tzpl_errNone && tzpl::chans(d.ins[0].type.shape) == 12,
              "ports for given arguments");
        check(getDefDesc(r.e, "passN", big, d) == tzpl_errResourceLimit, "refused arguments have no ports");
        check(getDefDesc(r.e, "vtest", d) && d.args.size() == 1 && d.args[0].name == "voices" && d.args[0].init == 4,
              "a fixed-size voiced def reports `voices`");
        check(getDefDesc(r.e, "counter", d) && d.args.empty(), "an ordinary def has no arguments");

        GraphDesc g;
        check(getGraphDesc(r.e, 0, g), "graph view");
        bool found = false;
        for (LiveNodeDesc const& ln : g.nodes)
            if (ln.nodeID == 12) found = ln.args.size() == 2 && ln.args[0] == 3 && ln.args[1] == 4;
        check(found, "the graph view has the node's arguments");

        // replaceNode compares the nodes' own shapes
        check(r.now([&] { newNode("passN", 15, six); replaceNode(13, 15); }) == tzpl_errChanMismatch,
              "replaceNode refuses a node of another size");
        check(r.now([&] { newNode("passN", 15, three); replaceNode(13, 15); }) == tzpl_errNone,
              "and accepts one of the same size");
    }
    for (int voices : {1, 4, 7}) {
        gCase = std::format("node args: vtestN {} voices", voices);
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(voices), 10);
        i64 args[1] = {voices};
        check(r.now([&] { newNode("vtestN", 11, args); connect({11, 0}, {10, 0}); }) == tzpl_errNone,
              "newNode with a voice count");
        Node* n = r.e->silos_[0].nrt_getNode(11);
        check(n && n->voicer_ && n->ins[0].chans_ == voices * 2, "notes has a row per voice");
        f32 p[1] = {100.f};
        for (int k = 0; k < voices; ++k) r.at(20. + 10. * k, [&] { noteOn(11, k + 1, 1, p); });
        r.renderTo(300);
        check((int)vtestResets.size() == voices, std::format("{} notes start", voices));
        bool distinct = true;
        for (size_t a = 0; a < vtestResets.size(); ++a)
            for (size_t b = a + 1; b < vtestResets.size(); ++b)
                distinct = distinct && vtestResets[a].voice != vtestResets[b].voice;
        check(distinct, "each on its own voice (more than the def's default 4 when asked)");
        bool all = true;
        for (int v = 0; v < voices; ++v) all = all && rec("rec", v)[290] != 0.f;
        check(all, "every voice sounds");
    }
    {
        gCase = "node args: graph def";
        Rig r(64, 100);
        // pg(chans = 2): passN(chans) -> passN(6). Up to 6 broadcast into 6.
        GraphDefDesc d;
        d.name = "pg";
        d.nodes = {"passN", "passN"};
        d.links = {{0, 0, 1, 0}};
        d.inlets = {{"in", {{0, 0}}}};
        d.outlets = {{"out", 1, 0}};
        d.args = {{"chans", 2}};
        d.nodeArgs = {{0, {{true, 0}}}, {1, {{false, 6}}}};
        std::string msg;
        check(defineGraph(r.e, d, &msg) == tzpl_errNone, "define a graph def with an argument: " + msg);
        DefDesc dd;
        check(getDefDesc(r.e, "pg", dd) && dd.args.size() == 1 && dd.args[0].name == "chans" && dd.args[0].init == 2
              && tzpl::chans(dd.ins[0].type.shape) == 2 && tzpl::chans(dd.outs[0].type.shape) == 6,
              "the graph def has the argument; its ports are those of the defaults");
        i64 three[1] = {3}, eight[1] = {8};
        check(getDefDesc(r.e, "pg", three, dd) == tzpl_errNone && tzpl::chans(dd.ins[0].type.shape) == 3
              && tzpl::chans(dd.outs[0].type.shape) == 6, "ports for [3]");
        addRec(r, "rec", tzpl::shapeRow(6), 10);
        check(r.now([&] { newNode("pg", 11, three); connect({11, 0}, {10, 0}); }) == tzpl_errNone, "a node with [3]");
        Node* n = r.e->silos_[0].nrt_getNode(11);
        Node* a = subgraphInner(n, 0);
        Node* b = subgraphInner(n, 1);
        check(n && n->ins[0].chans_ == 3 && n->outs[0].chans_ == 6, "the outer ports are 3 in, 6 out");
        check(a && b && a->outs[0].chans_ == 3 && b->ins[0].chans_ == 6, "the inner nodes are sized");
        check(a && b && b->ins[0].chanPtrs_[4] == a->outs[0].bufs_[1], "inner link broadcasts by pointer");
        r.now([&] { setAll(11, 0, {1., 2., 3.}); });
        r.renderTo(200);
        bool ok = true;
        for (int c = 0; c < 6; ++c) ok = ok && rec("rec", c)[150] == (f32)(c % 3 + 1);
        check(ok, "3 channels come out as 6");
        check(r.now([&] { newNode("pg", 12); }) == tzpl_errNone, "a node at the defaults");
        n = r.e->silos_[0].nrt_getNode(12);
        check(n && n->ins[0].chans_ == 2, "is 2 wide");
        check(r.now([&] { newNode("pg", 13, eight); }) == tzpl_errChanMismatch, "[8] is refused: 8 does not broadcast to 6");
        check(r.e->silos_[0].nrt_getNode(13) == nullptr, "and makes no node");

        // constants only: a graph def with no arguments of its own
        GraphDefDesc c;
        c.name = "p5";
        c.nodes = {"passN"};
        c.inlets = {{"in", {{0, 0}}}};
        c.outlets = {{"out", 0, 0}};
        c.nodeArgs = {{0, {{false, 5}}}};
        check(defineGraph(r.e, c, &msg) == tzpl_errNone, "an inner node with a constant argument: " + msg);
        check(getDefDesc(r.e, "p5", dd) && dd.args.empty() && tzpl::chans(dd.outs[0].type.shape) == 5, "5 wide, no arguments");
        check(r.now([&] { newNode("p5", 14); }) == tzpl_errNone, "a node of it");
        n = r.e->silos_[0].nrt_getNode(14);
        check(n && n->outs[0].chans_ == 5 && subgraphInner(n, 0)->ins[0].chans_ == 5, "is 5 wide inside and out");

        // one inlet into a 2-wide and a 1-wide input, the wide one first:
        // the inlet is 1 wide (the input the other broadcasts from)
        GraphDefDesc w;
        w.name = "w21";
        w.nodes = {"passN", "passN"};
        w.inlets = {{"in", {{0, 0}, {1, 0}}}};
        w.outlets = {{"a", 0, 0}, {"b", 1, 0}};
        w.nodeArgs = {{0, {{false, 2}}}, {1, {{false, 1}}}};
        check(defineGraph(r.e, w, &msg) == tzpl_errNone, "an inlet into inputs 2 and 1 wide: " + msg);
        check(getDefDesc(r.e, "w21", dd) && tzpl::chans(dd.ins[0].type.shape) == 1, "the inlet is 1 wide");
        check(r.now([&] { newNode("w21", 16); }) == tzpl_errNone, "a node of it");
        n = r.e->silos_[0].nrt_getNode(16);
        a = subgraphInner(n, 0);
        check(n && a && n->ins[0].chans_ == 1 && a->ins[0].chans_ == 2, "outer 1 wide, the first inner input 2");
        GraphDefDesc w23 = w; w23.name = "bad"; w23.nodeArgs = {{0, {{false, 2}, {false, 3}}}, {1, {{false, 3}, {false, 2}}}};
        check(defineGraph(r.e, w23, &msg) == tzpl_errChanMismatch, "inputs 2x3 and 3x2: neither broadcasts to the other");

        // a voiced inner def sized by the graph def's argument
        GraphDefDesc v;
        v.name = "vg";
        v.nodes = {"vtestN"};
        v.inlets = {{"notes", {{0, 0}}}};
        v.outlets = {{"out", 0, 0}};
        v.args = {{"voices", 4}};
        v.nodeArgs = {{0, {{true, 0}}}};
        check(defineGraph(r.e, v, &msg) == tzpl_errNone, "a voiced graph def with a voice count: " + msg);
        i64 seven[1] = {7};
        check(r.now([&] { newNode("vg", 15, seven); connect({15, 0}, kOut); }) == tzpl_errNone, "seven voices");
        n = r.e->silos_[0].nrt_getNode(15);
        check(n && n->voicer_ && n->ins[0].chans_ == 14 && n->outs[0].chans_ == 7, "the outer voicer has seven rows");
        f32 p[1] = {100.f};
        vtestResets.clear();
        for (int k = 0; k < 7; ++k) r.at(210. + k, [&] { noteOn(15, k + 1, 1, p); });
        r.renderTo(300);
        bool distinct = vtestResets.size() == 7;
        for (size_t x = 0; x < vtestResets.size(); ++x)
            for (size_t y = x + 1; y < vtestResets.size(); ++y) distinct = distinct && vtestResets[x].voice != vtestResets[y].voice;
        check(distinct, "seven notes on seven voices");

        // definition errors
        GraphDefDesc e1 = d; e1.name = "bad"; e1.nodeArgs = {{0, {{true, 3}}}};
        check(defineGraph(r.e, e1, &msg) != tzpl_errNone, "a reference to an argument the graph def lacks");
        GraphDefDesc e2 = d; e2.name = "bad"; e2.nodeArgs = {{0, {{false, 8}}}, {1, {{false, 6}}}};
        check(defineGraph(r.e, e2, &msg) == tzpl_errChanMismatch, "a link that does not broadcast at the defaults");
        GraphDefDesc e3 = d; e3.name = "bad"; e3.nodeArgs = {{0, {{false, 9}, {false, 9}}}};
        check(defineGraph(r.e, e3, &msg) == tzpl_errResourceLimit, "arguments the inner def refuses");
        GraphDefDesc e4 = v; e4.name = "bad"; e4.nodes = {"vtest"};
        check(defineGraph(r.e, e4, &msg) == tzpl_errNotImplemented, "a fixed-size voiced def cannot be limited inside a graph def");
        check(!getDefDesc(r.e, "bad", dd), "nothing was registered");

        // an NRT render's engine gets the same graph defs
        EngineConfig cfg; cfg.blockSize = 64;
        AudioStreamParameters asp{}; asp.deviceName = "nrt"; asp.channels = 2; asp.bufferFrames = 64; asp.sampleRate = 1000.;
        Engine* e2n = newEngineNRT(cfg, asp);
        copyNodeDefs(r.e, e2n);
        check(getDefDesc(e2n, "pg", three, dd) == tzpl_errNone && tzpl::chans(dd.ins[0].type.shape) == 3,
              "copyNodeDefs carries the arguments");
        freeEngine(e2n);
    }
    {
        gCase = "node args: churn";
        Rig r(64, 64);
        for (int k = 0; k < 200; ++k) {
            i64 args[1] = {1 + k % 9};
            r.now([&] { newNode(k % 2 ? "vtestN" : "passN", 100 + k, args); });
        }
        r.renderTo(128);
        for (int k = 0; k < 200; ++k) r.now([&] { freeNode(100 + k); });
        r.renderTo(256);
        check(r.e->silos_[0].nrt_getNode(150) == nullptr, "200 sized nodes made and freed");
    }
}

// A silo task scheduler stand-in: one task that plays a note at its wake time.
struct FakeTasks {
    f64 wake;
    bool fired = false;
};

f64 fakeNext(void* sched, Silo*) {
    auto* t = static_cast<FakeTasks*>(sched);
    return t->fired ? INFINITY : t->wake;
}

void fakeRun(void* sched, Silo* s, f64 time) {
    auto* t = static_cast<FakeTasks*>(sched);
    if (t->fired || time < t->wake) return;
    t->fired = true;
    f32 p[1] = {50.f};
    rtNoteOn(s, 11, 9, 1, p);
}

struct InstallTasksCmd : Command {
    FakeTasks* t;
    explicit InstallTasksCmd(FakeTasks* t) : t(t) {}
    void doRT(Silo* s) override {
        s->taskSched_ = t;
        s->taskNextFn_ = fakeNext;
        s->taskRunFn_ = fakeRun;
    }
};

void testTasks() {
    gCase = "silo task wakeups";
    FakeTasks tasks{133.5};
    Rig r(64, 100);
    addRec(r, "rec", tzpl::shapeRow(4), 10);
    r.now([&] {
        newNode("vtest", 11);
        connect({11, 0}, {10, 0});
        sendCommand(new InstallTasksCmd(&tasks));
    });
    r.renderTo(300);
    checkSeries(rec("rec", 0), 0, 300, [](int k) {
        return k < 134 ? 0. : 50. + (k - 134);
    }, 0., "note from a task at 133.5");
}

void testSilosTapsLimiter() {
    gCase = "multi-silo mixdown";
    {
        Rig r(64, 100, 3);
        createPassNode(r.e, "p1", tzpl::shapeRow(1));
        for (int s = 0; s < 3; ++s) {
            r.now([&] {
                newNode("p1", 20);
                setAll(20, 0, {0.1 * (s + 1)});
                connect({20, 0}, kOut);
            }, s);
        }
        r.renderTo(200);
        bool ok = true;
        for (int k = 0; k < 200; ++k)
            ok = ok && std::fabs(r.outAt(k, 0) - 0.6f) < 1e-6 && std::fabs(r.outAt(k, 1) - 0.6f) < 1e-6;
        check(ok, "three silos sum to 0.6 on both channels");
    }
    gCase = "taps";
    {
        Rig r(64, 100);
        createPassNode(r.e, "p1", tzpl::shapeRow(1));
        r.now([&] {
            newNode("p1", 20);
            setAll(20, 0, {0.5});
            connect({20, 0}, kOut);
            tapOutlet(20, 0, 77, tapMeter);
        });
        r.renderTo(2000);
        check(std::fabs(tapPeak(r.e, 77) - 0.5f) < 1e-6, std::format("tap peak {}", tapPeak(r.e, 77)));
        check(std::fabs(tapRms(r.e, 77) - 0.5f) < 1e-5, std::format("tap rms {}", tapRms(r.e, 77)));
        // Cut off from the output, the node stops running: its tap reads
        // silence, not the 0.5 left in its buffer.
        r.now([&] { disconnectOutput({20, 0}); });
        r.renderTo(4000);
        check(tapPeak(r.e, 77) == 0.f && tapRms(r.e, 77) == 0.f,
              std::format("tap on a node that stopped running: peak {} rms {}",
                          tapPeak(r.e, 77), tapRms(r.e, 77)));
    }
    gCase = "safety limiter";
    {
        Rig r(64, 100);
        safetyLimiter(r.e, kOn);
        createPassNode(r.e, "p1", tzpl::shapeRow(1));
        r.now([&] { newNode("p1", 20); setAll(20, 0, {4.}); connect({20, 0}, kOut); });
        r.renderTo(3000);
        f32 mx = 0;
        for (f32 x : r.out) mx = std::max(mx, std::fabs(x));
        check(mx <= 1.0001f, std::format("limited to full scale, peak {}", mx));
    }
}

// ---------------------------------------------------------------------------
// Subgraph nodes: a graph def instantiated as one node (tzpl_subgraph.hpp).

// y = x * k + c over the stereo "*" and "+": inlets x, k (init 3), c;
// run order "*", "+".
GraphDefDesc scaleOffsetDef(char const* name, f64 kInit = 3.) {
    GraphDefDesc d;
    d.name = name;
    d.nodes = {"+", "*"};                       // given out of run order
    d.links = {{1, 0, 0, 0}};                   // * -> +.a
    GraphDefDesc::Inlet k{"k", {{1, 1}}};
    k.hasSpec = true;
    k.spec.lo = 0.; k.spec.hi = 10.; k.spec.init = kInit;
    d.inlets = {{"x", {{1, 0}}}, k, {"c", {{0, 1}}}};
    d.outlets = {{"out", 0, 0}};
    return d;
}

// A scenario run twice, with the same edits: once on a subgraph node (id 12)
// and once on the same nodes patched flat ("*" 21 -> "+" 22). Returns what
// the rec node heard.
std::vector<f32> scaleOffsetRun(bool sub, int block, int dev,
                                std::function<void(Rig&, PortAddr x, PortAddr k, PortAddr c, PortAddr out)> const& edits) {
    Rig r(block, dev);
    createAddOpNode(r.e);
    createMulOpNode(r.e);
    addRec(r, "y", tzpl::shapeRow(2), 10);
    PortAddr x, k, c, out;
    if (sub) {
        check(defineGraph(r.e, scaleOffsetDef("so")) == tzpl_errNone, "defineGraph so");
        r.now([&] { newNode("so", 12); connect({12, 0}, {10, 0}); });
        x = {12, 0}; k = {12, 1}; c = {12, 2}; out = {12, 0};
    } else {
        r.now([&] {
            newNode("*", 21);
            newNode("+", 22);
            connect({21, 0}, {22, 0});
            connect({22, 0}, {10, 0});
            setAll(21, 1, {3.});
        });
        x = {21, 0}; k = {21, 1}; c = {22, 1}; out = {22, 0};
    }
    edits(r, x, k, c, out);
    r.renderTo(600);
    return rec("y");
}

void checkSame(std::vector<f32> const& a, std::vector<f32> const& b, int n, char const* what) {
    bool ok = (int)a.size() >= n && (int)b.size() >= n;
    int firstBad = -1;
    for (int i = 0; ok && i < n; ++i)
        if (a[i] != b[i]) { ok = false; firstBad = i; }
    check(ok, firstBad < 0 ? std::format("{}: too short ({} / {})", what, a.size(), b.size())
                           : std::format("{}: subgraph {} flat {} at sample {}", what, a[firstBad], b[firstBad], firstBad));
}

void testSubgraphs() {
    // The chain as a subgraph: same samples as the flat patch, under edits
    // that split blocks.
    for (int block : {64, 7}) {
        for (int dev : {64, 37}) {
            gCase = std::format("subgraph chain block {} device {}", block, dev);
            auto edits = [](Rig& r, PortAddr x, PortAddr k, PortAddr c, PortAddr) {
                r.now([&] { newNode("counter", 11); });
                r.at(100.5, [&] { connect({11, 0}, x); });          // mid-block connect
                r.at(150., [&] { setAll(c.nodeID, c.index, {5.}); });
                r.at(203.25, [&] { setAll(k.nodeID, k.index, {7.}, 0.05); });   // a ramp on an inlet
                r.at(330., [&] { newNode("counter", 14); connect({14, 0}, x); });   // fan-in onto the inlet
                r.at(400.5, [&] { disconnectInput(x); });
            };
            auto s = scaleOffsetRun(true, block, dev, edits);
            auto f = scaleOffsetRun(false, block, dev, edits);
            checkSame(s, f, 590, "chain under edits");
            // and it is the closed form where that is easy to state
            checkSeries(s, 0, 101, [](int) { return 0.; }, 0., "before the connect: 0 * 3 + 0");
            checkSeries(s, 101, 150, [](int k) { return 3. * (k - 101); }, 0., "x * k (k from its spec)");
            checkSeries(s, 150, 203, [](int k) { return 3. * (k - 101) + 5.; }, 0., "x * k + c");
            checkSeries(s, 410, 590, [](int) { return 5.; }, 0., "x disconnected: c alone");
        }
    }
    {
        // Neither edge copies samples: the inner "*" reads the counter's
        // buffer, and the rec node reads the inner "+"'s buffers.
        gCase = "subgraph zero copy";
        Rig r(64, 64);
        createAddOpNode(r.e);
        createMulOpNode(r.e);
        addRec(r, "y", tzpl::shapeRow(2), 10);
        check(defineGraph(r.e, scaleOffsetDef("so")) == tzpl_errNone, "defineGraph");
        r.now([&] {
            newNode("counter", 11);
            newNode("so", 12);
            connect({11, 0}, {12, 0});
            connect({12, 0}, {10, 0});
        });
        r.renderTo(128);
        Silo& s = r.e->silos_[0];
        Node* counter = s.nrt_getNode(11);
        Node* sg = s.nrt_getNode(12);
        Node* recNode = s.nrt_getNode(10);
        Node* mul = subgraphInner(sg, 0);
        Node* add = subgraphInner(sg, 1);
        check(mul && add && !subgraphInner(sg, 2), "two inner nodes, sorted * then +");
        if (mul && add) {
            check(std::strcmp(mul->def->info_.name, "*") == 0 && std::strcmp(add->def->info_.name, "+") == 0,
                  "run order worked out at definition");
            for (int c = 0; c < 2; ++c) {
                check(mul->ins[0].chanPtrs_[c] == counter->outs[0].bufs_[0],
                      "inner input reads the outer source's buffer");
                check(add->ins[0].chanPtrs_[c] == mul->outs[0].bufs_[c], "inner link is a pointer");
                check(recNode->ins[0].chanPtrs_[c] == add->outs[0].bufs_[c],
                      "outer destination reads the inner output's buffer");
                check(sg->outs[0].bufs_[c] == add->outs[0].bufs_[c], "the outlet is the inner output");
            }
            check(mul->nodeID == -1 && !s.nrt_getNode(-1), "inner nodes are hidden, in no table");
        }
        checkSeries(rec("y"), 0, 128, [](int k) { return 3. * k; }, 0., "counter * 3");
        // An unconnected inlet is a constant to the inner node.
        check(mul->ins[1].isConst_[0] == 1, "unconnected inlet reaches the inner node as constant");
        check(mul->ins[0].isConst_[0] == 0, "a connected one does not");
    }
    for (int block : {4, 64, 256}) {
        // Start and free mid-block: the inner counter runs exactly the
        // samples the subgraph node does.
        gCase = std::format("subgraph start/free block {}", block);
        Rig r(block, 100);
        createMulOpNode(r.e);
        addRec(r, "y", tzpl::shapeRow(2), 10);
        GraphDefDesc d;
        d.name = "cnt2";
        d.nodes = {"counter", "*"};
        d.links = {{0, 0, 1, 0}};
        d.values = {{1, 1, {2.}}};
        d.outlets = {{"out", 1, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph cnt2");
        r.at(17.3, [&] { newNode("cnt2", 11); connect({11, 0}, {10, 0}); });
        r.at(150., [&] { freeNode(11); });
        r.renderTo(400);
        checkSeries(rec("y"), 0, 400, [](int k) {
            return k < 18 || k >= 150 ? 0. : 2. * (k - 18);
        }, 0., "inner counter * 2, start 17.3, free 150");
    }
    for (int mode = 0; mode < 2; ++mode) {
        // A cycle inside the subgraph, both feedback modes.
        gCase = mode ? "subgraph inner cycle, block mode" : "subgraph inner cycle, sample mode";
        // (block mode: whole 64-sample blocks, so "a block late" is 64)
        Rig r(64, mode ? 64 : 37);
        if (mode) feedbackMode(r.e, 0, FeedbackMode::block);
        createAddOpNode(r.e);
        addRec(r, "y", tzpl::shapeRow(2), 10);
        GraphDefDesc d;
        d.name = "integ";
        d.nodes = {"+"};
        d.links = {{0, 0, 0, 1}};        // closes the cycle
        d.inlets = {{"x", {{0, 0}}}};
        d.outlets = {{"out", 0, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "a self-connection is accepted");
        r.now([&] { newNode("counter", 11); newNode("integ", 12); connect({11, 0}, {12, 0}); connect({12, 0}, {10, 0}); });
        r.renderTo(400);
        if (mode) {
            std::vector<f64> want(400);
            for (int k = 0; k < 400; ++k) want[k] = k + (k >= 64 ? want[k - 64] : 0.);
            checkSeries(rec("y"), 0, 384, [&](int k) { return want[k]; }, 0., "y = k + y[k-64]");
        } else {
            checkSeries(rec("y"), 0, 300, [](int k) { return 0.5 * k * (k + 1); }, 0., "y = k + y[k-1]");
        }
    }
    {
        gCase = "subgraph inner cycle through two nodes";
        Rig r(64, 37);
        createAddOpNode(r.e);
        createPassNode(r.e, "p2", tzpl::shapeRow(2));
        addRec(r, "y", tzpl::shapeRow(2), 10);
        GraphDefDesc d;
        d.name = "integ2";
        d.nodes = {"+", "p2"};
        d.links = {{0, 0, 1, 0}, {1, 0, 0, 1}};
        d.inlets = {{"x", {{0, 0}}}};
        d.outlets = {{"out", 1, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "a two-node cycle is accepted");
        r.now([&] { newNode("counter", 11); newNode("integ2", 12); connect({11, 0}, {12, 0}); connect({12, 0}, {10, 0}); });
        r.renderTo(400);
        auto const& y = rec("y");
        bool lagged = y.size() > 2 && y[1] == 0.f;
        checkSeries(y, 0, 300, [&](int k) { return lagged ? 0.5 * k * (k - 1) : 0.5 * k * (k + 1); }, 0.,
                    "integral through + and pass");
    }
    {
        // An outer cycle through a subgraph node: the whole subgraph runs a
        // sample at a time.
        gCase = "outer cycle through a subgraph";
        Rig r(64, 37);
        createAddOpNode(r.e);
        createPassNode(r.e, "p2", tzpl::shapeRow(2));
        addRec(r, "y", tzpl::shapeRow(2), 10);
        GraphDefDesc d;
        d.name = "sum";
        d.nodes = {"+", "p2"};
        d.links = {{0, 0, 1, 0}};
        d.inlets = {{"a", {{0, 0}}}, {"b", {{0, 1}}}};
        d.outlets = {{"out", 1, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph sum");
        check(r.now([&] {
            newNode("counter", 11);
            newNode("sum", 12);
            connect({11, 0}, {12, 0});
            connect({12, 0}, {12, 1});
            connect({12, 0}, {10, 0});
        }) == tzpl_errNone, "outer self-connection on a subgraph node");
        r.renderTo(400);
        checkSeries(rec("y"), 0, 300, [](int k) { return 0.5 * k * (k + 1); }, 0., "y = k + y[k-1]");
    }
    {
        // One inlet feeding two inner inputs, one of them by broadcasting;
        // two outlets; setInput by inlet name.
        gCase = "subgraph inlet fan-out, named inlets";
        Rig r(64, 64);
        createAddOpNode(r.e);
        createPassNode(r.e, "p1", tzpl::shapeRow(1));
        addRec(r, "y", tzpl::shapeRow(2), 10);
        addRec(r, "z", tzpl::shapeRow(1), 9);
        GraphDefDesc d;
        d.name = "fan";
        d.nodes = {"p1", "+"};
        d.inlets = {{"v", {{0, 0}, {1, 0}, {1, 1}}}};   // mono, to p1 and (broadcast) both + inputs
        d.outlets = {{"sum", 1, 0}, {"thru", 0, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph fan");
        DefDesc dd;
        check(getDefDesc(r.e, "fan", dd) && dd.ins.size() == 1 && dd.outs.size() == 2
              && dd.ins[0].name == "v" && dd.outs[1].name == "thru", "the graph def is described as a def");
        r.now([&] { newNode("fan", 12); connect({12, 0}, {10, 0}); connect({12, 1}, {9, 0}); });
        r.at(100., [&] {
            f64 v[1] = {4.};
            setInput(12, "v", Region::all(), std::span<f64 const>(v));
        });
        r.renderTo(300);
        checkSeries(rec("y"), 0, 300, [](int k) { return k < 100 ? 0. : 8.; }, 0., "v + v");
        checkSeries(rec("z"), 0, 300, [](int k) { return k < 100 ? 0. : 4.; }, 0., "v through");
    }
    {
        // replaceNode between two subgraph nodes; redefinition leaves live
        // instances alone; many instances come and go.
        gCase = "subgraph replace, redefine, churn";
        Rig r(64, 64);
        createAddOpNode(r.e);
        createMulOpNode(r.e);
        addRec(r, "y", tzpl::shapeRow(2), 10);
        check(defineGraph(r.e, scaleOffsetDef("so", 3.)) == tzpl_errNone, "define so (k 3)");
        r.now([&] { newNode("counter", 11); newNode("so", 12); connect({11, 0}, {12, 0}); connect({12, 0}, {10, 0}); });
        r.renderTo(128);
        check(defineGraph(r.e, scaleOffsetDef("so", 10.)) == tzpl_errNone, "redefine so (k 10)");
        r.renderTo(256);
        checkSeries(rec("y"), 0, 256, [](int k) { return 3. * k; }, 0., "the live instance keeps its def");
        check(r.at(300., [&] { newNode("so", 13); replaceNode(12, 13); freeNode(12); }) == tzpl_errNone,
              "replace with an instance of the new def");
        r.renderTo(448);
        checkSeries(rec("y"), 300, 448, [](int k) { return 10. * k; }, 0., "replaced: k 10");
        for (int i = 0; i < 200; ++i) {
            r.now([&] { newNode("so", 1000 + i); connect({11, 0}, {1000 + i, 0}); connect({1000 + i, 0}, {10, 0}); });
            if (i % 8 == 7) r.renderTo(r.rendered + 64);
            if (i >= 4) r.now([&] { freeNode(1000 + i - 4); });
        }
        r.now([&] { for (int i = 196; i < 200; ++i) freeNode(1000 + i); });
        i64 from = r.rendered + 64;
        r.renderTo(from + 128);
        checkSeries(rec("y"), (int)from, (int)from + 128, [](int k) { return 10. * k; }, 0., "after 200 instances came and went");
    }
    for (int block : {1, 64, 256}) {
        // A voiced graph def: the engine's voicer drives the inner node.
        gCase = std::format("subgraph voices block {}", block);
        Rig r(block, 100);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        GraphDefDesc d;
        d.name = "vsub";
        d.nodes = {"vtest"};
        d.inlets = {{"notes", {{0, 0}}}};
        d.outlets = {{"out", 0, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph vsub");
        r.now([&] { newNode("vsub", 11); connect({11, 0}, {10, 0}); });
        f32 p100[1] = {100.f}, p7[1] = {7.f};
        check(r.at(20., [&] { noteOn(11, 1, 1, p100); }) == tzpl_errNone, "noteOn on a voiced subgraph");
        r.at(25.5, [&] { noteOn(11, 2, 1, p7); });
        r.at(50., [&] { noteOff(11, 1); });
        r.renderTo(300);
        checkSeries(rec("rec", 0), 0, 300, [](int k) {
            return k < 20 || k >= 50 ? 0. : 100. + (k - 20);
        }, 0., "voice 0");
        checkSeries(rec("rec", 1), 0, 300, [](int k) { return k < 26 ? 0. : 7. + (k - 26); }, 0., "voice 1");
        bool ok = vtestResets.size() == 2 && vtestResets[0].sample == 20 && vtestResets[0].voice == 0
                  && vtestResets[1].sample == 26 && vtestResets[1].voice == 1;
        check(ok, std::format("resetVoice forwarded at 20 (v0) and 26 (v1); got {} resets", vtestResets.size()));
    }
    {
        // A voiced subgraph limited to two voices, like any voiced def.
        gCase = "subgraph voice limit";
        Rig r(64, 100);
        addRec(r, "rec", tzpl::shapeRow(4), 10);
        GraphDefDesc d;
        d.name = "vsub";
        d.nodes = {"vtest"};
        d.inlets = {{"notes", {{0, 0}}}};
        d.outlets = {{"out", 0, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph vsub");
        i64 two[1] = {2};
        check(r.now([&] { newNode("vsub", 11, two); connect({11, 0}, {10, 0}); }) == tzpl_errNone,
              "a voiced subgraph takes a voice count");
        f32 p[1] = {1.f};
        for (int k = 0; k < 4; ++k) r.at(20. + 10. * k, [&] { noteOn(11, k + 1, 1, p); });
        r.renderTo(200);
        bool upper = false;
        for (int k = 0; k < 200; ++k) upper = upper || rec("rec", 2)[k] != 0.f || rec("rec", 3)[k] != 0.f;
        check(!upper, "voices 2 and 3 never sound");
    }
    for (int block : {1, 64}) {
        // A graph def's buffer bound into two inner nodes, its bank into
        // one: replacing them through the subgraph node reaches each.
        gCase = std::format("subgraph buffers and banks block {}", block);
        Rig r(block, 64);
        createAddOpNode(r.e);
        createBufProbeNode(r.e);
        addRec(r, "rec", tzpl::shapeRow(2), 10);   // + is stereo
        GraphDefDesc d;
        d.name = "bsub";
        d.nodes = {"bufprobe", "bufprobe", "+"};
        d.links = {{0, 0, 2, 0}, {1, 0, 2, 1}};
        d.outlets = {{"out", 2, 0}};
        d.buffers = {{"wave", {{0, 0}, {1, 0}}}};
        d.banks = {{"samples", {{1, 0}}}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph bsub");
        DefDesc dd;
        check(getDefDesc(r.e, "bsub", dd) && dd.buffers.size() == 1 && dd.buffers[0].name == "wave"
              && dd.buffers[0].bufID == 0 && dd.banks.size() == 1 && dd.banks[0].name == "samples",
              "bsub has buffer 'wave' and bank 'samples'");
        r.now([&] { newNode("bsub", 11); connect({11, 0}, {10, 0}); });
        tzpl_Buffer* b = tzpl_createBuffer(1, 4);
        b->data[0][0] = 0.25;
        // (a swap takes effect at the start of the block it falls in: these
        // are on block boundaries)
        check(r.at(64., [&] { replaceBuffer(11, 0, b); }) == tzpl_errNone, "replaceBuffer on the subgraph node");
        check(r.at(128., [&] { replaceSampleBank(11, 0, tzpl_createSampleBank(3)); }) == tzpl_errNone,
              "replaceSampleBank on the subgraph node");
        check(r.at(192., [&] { resizeBuffer(11, 0, 1, 8); }) == tzpl_errNone, "resizeBuffer on the subgraph node");
        r.renderTo(256);
        checkSeries(rec("rec"), 0, 256, [](int k) {
            return k < 64 ? 0. : k < 128 ? 0.5 : k < 192 ? 3000.5 : 3000.;
        }, 0., "both probes read the buffer; one the bank; a resize clears it");
        // Freed once: the subgraph node's null swap empties every bound
        // store before the inner nodes go (ASan reports a double free).
        r.now([&] { freeNode(11); });
        r.renderTo(320);
    }
    {
        gCase = "subgraph definition errors";
        Rig r(64, 64);
        createAddOpNode(r.e);
        createPassNode(r.e, "p3", tzpl::shapeRow(3));
        createPassNode(r.e, "pd", tzpl::shapeRow(2), tzpl_kF64);
        std::string msg;
        auto base = [] {
            GraphDefDesc d;
            d.name = "bad";
            d.nodes = {"+", "+"};
            d.links = {{0, 0, 1, 0}};
            d.inlets = {{"x", {{0, 0}}}};
            d.outlets = {{"out", 1, 0}};
            return d;
        };
        auto d = base(); d.nodes[1] = "nope";
        check(defineGraph(r.e, d, &msg) == tzpl_errNodeDefNotFound && !msg.empty(), "unknown inner def");
        d = base(); d.nodes[1] = "pd";
        check(defineGraph(r.e, d) == tzpl_errTypeMismatch, "element type mismatch on a link");
        d = base(); d.nodes = {"p3", "+"};
        check(defineGraph(r.e, d) == tzpl_errChanMismatch, "a link that would need folding");
        d = base(); d.links.push_back({0, 0, 1, 0});
        check(defineGraph(r.e, d) == tzpl_errAlreadyAdded, "two sources into one inner input");
        d = base(); d.inlets.push_back({"y", {{1, 0}}});
        check(defineGraph(r.e, d) == tzpl_errAlreadyAdded, "an inlet onto a linked input");
        d = base(); d.values = {{0, 0, {1.}}};
        check(defineGraph(r.e, d) == tzpl_errAlreadyAdded, "a value on an inlet's input");
        d = base(); d.links[0].dstPort = 5;
        check(defineGraph(r.e, d) == tzpl_errInputOutOfRange, "no such inner input");
        d = base(); d.outlets[0].port = 3;
        check(defineGraph(r.e, d) == tzpl_errOutputOutOfRange, "no such inner output");
        d = base(); d.outlets.clear();
        check(defineGraph(r.e, d) == tzpl_errOutputOutOfRange, "no outlets");
        d = base(); d.buffers = {{"wave", {{0, 0}}}};
        check(defineGraph(r.e, d, &msg) == tzpl_errControlNotFound && msg.find("has no buffer 0") != std::string::npos,
              "a buffer bound to a node with no such buffer: " + msg);
        d = base(); d.banks = {{"samples", {{7, 0}}}};
        check(defineGraph(r.e, d) == tzpl_errNodeNotFound, "a bank bound to no such node");
        check(r.now([&] { newNode("bad", 12); }) == tzpl_errNodeDefNotFound, "a failed definition registers nothing");
        check(defineGraph(r.e, base()) == tzpl_errNone, "the base def is fine");
        d = base(); d.name = "outer"; d.nodes[0] = "bad";
        check(defineGraph(r.e, d, &msg) == tzpl_errNotImplemented, "a graph def inside a graph def");
        // The defs travel to an offline-render engine.
        Rig r2(64, 64);
        copyNodeDefs(r.e, r2.e);
        check(r2.now([&] { newNode("bad", 12); }) == tzpl_errNone, "graph defs are copied to another engine");
    }
    {
        // A node whose construction fails part way leaves nothing behind:
        // not its ID in the silo's NRT table (which once kept a pointer to
        // the freed node, so the ID stayed taken until a restart), nor a
        // reference to its def.
        gCase = "graph def: a node that fails to build";
        Rig r(64, 64);
        createAddOpNode(r.e);
        createFailAllocNode(r.e);
        GraphDefDesc d;
        d.name = "gfail";
        d.nodes = {"+", "failalloc"};   // the first inner node builds, the second fails
        d.links = {{0, 0, 1, 0}};
        d.inlets = {{"x", {{0, 0}}}};
        d.outlets = {{"out", 1, 0}};
        check(defineGraph(r.e, d) == tzpl_errNone, "defineGraph gfail");
        Silo& s = r.e->silos_[0];
        NodeDef* gdef = getNodeDef(r.e, "gfail");
        NodeDef* fdef = getNodeDef(r.e, "failalloc");
        int gRefs = gdef->refCount_, fRefs = fdef->refCount_;

        // a node already in the bin the failing IDs hash to
        i64 const id = 40, sameBin = id + (i64)kHashBins;
        check(r.now([&] { newNode("+", sameBin); }) == tzpl_errNone, "a node in the same bin");
        for (int k = 0; k < 2; ++k) {
            check(r.now([&] { newNode("gfail", id); }) == tzpl_errInternal,
                  std::format("newNode of the graph def fails (try {})", k + 1));
            check(s.nrt_getNode(id) == nullptr, "its ID is not in the NRT table");
            check(s.nrt_nodeTable_[id & kHashMask] == s.nrt_getNode(sameBin)
                  && s.nrt_getNode(sameBin)->nrt_list.next == nullptr,
                  "the bin holds only the other node");
        }
        check(r.now([&] { newNode("failalloc", id); }) == tzpl_errInternal, "newNode of the failing def itself fails");
        check(s.nrt_getNode(id) == nullptr, "and leaves no entry either");
        check(gdef->refCount_ == gRefs && fdef->refCount_ == fRefs, "the def references are given back");
        check(r.now([&] { newNode("+", id); connect({id, 0}, kOut); }) == tzpl_errNone, "the ID is free for a new node");
        check(r.now([&] { freeAllNodes(); }) == tzpl_errNone, "free all");
        r.renderTo(256);
        check(s.nrt_getNode(id) == nullptr && s.nrt_getNode(sameBin) == nullptr, "both nodes gone after free all");
    }
}

} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--verbose") == 0) gVerbose = true;

    testShapes();
    testDenormals();
    testBlockSizes();
    testStartFree();
    testStages();
    testRegions();
    testBroadcast();
    testXFades();
    testCycles();
    testEditOrders();
    testVoices();
    testVoiceLimit();
    testInitNoteParams();
    testNodeArgs();
    testTasks();
    testSilosTapsLimiter();
    testSubgraphs();

    if (gFailures == 0) {
        std::println("test_block_engine: {} checks passed", gChecks);
        return 0;
    }
    std::println("test_block_engine: {} of {} checks FAILED", gFailures, gChecks);
    return 1;
}
