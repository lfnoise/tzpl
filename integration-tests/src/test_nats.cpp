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
//  test_nats.cpp
//  integration-tests
//
//  Integration test for NATS support: client, dispatcher, and FFI.
//  Requires a running NATS server on localhost:4222.
//

#include "tzpl_nats.hpp"
#include "tzpl_nats_ffi.hpp"
#include "tzpl_nats_vm_handlers.hpp"
#include "tzpl_audio_engine_ffi.hpp"
#include "tzpl_clock_ffi.hpp"
#include "tzpl_app_context.hpp"
#include "tzpl.hpp"
#include "module_compiler.hpp"
#include "tzpl_client_interface.hpp"
#include "tzpl_test_plugins.hpp"
#include <print>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <map>
#include <unistd.h>

// ---------------------------------------------------------------------------
// Test runner helpers
// ---------------------------------------------------------------------------

static int gTestsPassed = 0;
static int gTestsFailed = 0;
static int gTestsSkipped = 0;

static void check(bool condition, std::string_view description) {
    if (condition) {
        std::print("  PASS: {}\n", description);
        ++gTestsPassed;
    } else {
        std::print("  FAIL: {}\n", description);
        ++gTestsFailed;
    }
}

static void skip(std::string_view description) {
    std::print("  SKIP: {}\n", description);
    ++gTestsSkipped;
}

// ---------------------------------------------------------------------------
// Create a minimal test engine
// ---------------------------------------------------------------------------

static engine::Engine* makeTestEngine() {
    engine::AudioStreamParameters params{};
    params.channels = 2;
    params.bufferFrames = 512;
    params.sampleRate = 44100.0;
    params.deviceName = "default";
    params.firstChannel = 0;

    engine::EngineConfig config;
    config.numSilos = 1;

    engine::Engine* eng = engine::newEngine(config, params);
    engine::createSineNode(eng);
    return eng;
}

// ---------------------------------------------------------------------------
// Check if NATS server is available
// ---------------------------------------------------------------------------

static bool natsServerAvailable() {
    nats::NatsClient client;
    bool ok = client.connect("nats://127.0.0.1:4222");
    if (ok) client.disconnect();
    return ok;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

static void test_connect_disconnect() {
    std::print("Test: NATS client connect and disconnect\n");

    nats::NatsClient client;
    check(!client.isConnected(), "client not connected initially");
    check(client.url().empty(), "url is empty when not connected");

    bool ok = client.connect("nats://127.0.0.1:4222");
    check(ok, "client connects to localhost:4222");
    check(client.isConnected(), "client is connected after connect");
    check(client.url() == "nats://127.0.0.1:4222", "url is correct");

    client.disconnect();
    check(!client.isConnected(), "client not connected after disconnect");
    check(client.url().empty(), "url is empty after disconnect");
}

static void test_publish_subscribe() {
    std::print("Test: NATS publish and subscribe\n");

    nats::NatsClient client;
    client.connect("nats://127.0.0.1:4222");

    std::atomic<bool> received{false};
    std::string receivedData;

    nats::NatsDispatcher dispatcher;
    dispatcher.addHandler("test.ping", [&](const char*, const char* data, int len, const char*) {
        receivedData = std::string(data, len);
        received = true;
    });
    dispatcher.subscribeAll(client);

    // Publish a message
    client.publish("test.ping", "hello");

    // Wait briefly for delivery
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    check(received.load(), "subscriber received message");
    check(receivedData == "hello", "received correct payload");

    dispatcher.unsubscribeAll();
    client.disconnect();
}

static void test_request_reply() {
    std::print("Test: NATS request/reply\n");

    nats::NatsClient client;
    client.connect("nats://127.0.0.1:4222");

    nats::NatsDispatcher dispatcher;
    dispatcher.setClient(&client);
    dispatcher.addHandler("test.echo", [&](const char*, const char* data, int len, const char* reply) {
        if (reply && reply[0]) {
            client.publish(reply, data, len);
        }
    });
    dispatcher.subscribeAll(client);

    // Request
    std::string reply = client.request("test.echo", "world", 5, 1000);
    check(reply == "world", "request/reply echoes payload");

    dispatcher.unsubscribeAll();
    client.disconnect();
}

static void test_engine_commands() {
    std::print("Test: NATS engine command dispatch\n");

    engine::Engine* eng = makeTestEngine();

    nats::NatsClient client;
    client.connect("nats://127.0.0.1:4222");

    nats::NatsDispatcher dispatcher;
    dispatcher.setEngine(eng);
    dispatcher.setClient(&client);
    nats::registerEngineHandlers(dispatcher);
    dispatcher.subscribeAll(client);

    // Query isAudioRunning via NATS (should be false)
    std::string reply = client.request("engine.isAudioRunning", "", 0, 1000);
    check(reply == "0", "engine.isAudioRunning returns 0 when not running");

    // The input forms take a port index or an input name as their second
    // argument. The built-in sinosc def has no input "nosuch", so the
    // by-name sets abort at submit (errInputOutOfRange); the point is that
    // the name parses as a name (not atoi'd to 0). The trailing request
    // roundtrip proves every handler ran without crashing.
    engine::begin(eng);
    engine::newNode("sinosc", 700);
    engine::go(0);
    client.publish("engine.setInput", "700 nosuch 0.5");
    client.publish("engine.setInput", "700 0 440");
    client.publish("engine.setInputAt", "700 0 0 330");
    client.publish("engine.setInputRamp", "700 0 0.1 0 220");
    client.publish("engine.setInputX", "700 0 110 0.1 0");
    client.publish("engine.setInputX", "700 0 110 0.1");        // curve optional
    client.publish("engine.disconnectInputX", "700 0 0.1");
    client.publish("engine.reconnectOutput", "700 0 700 0 0.05 0");
    client.publish("engine.impulseInput", "700 nosuch 1");
    client.publish("engine.noteSetParams", "700 1 0 0.5");
    client.publish("engine.noteSetParamsRamp", "700 1 0 0.2 0.5");
    reply = client.request("engine.isAudioRunning", "", 0, 1000);
    check(reply == "0", "input and noteSetParams forms dispatched without crash");

    dispatcher.unsubscribeAll();
    client.disconnect();
    engine::freeEngine(eng);
}

// ---------------------------------------------------------------------------
// Full NRTVM + NATS test environment
// ---------------------------------------------------------------------------

struct NatsVMTestEnv {
    ts::TypeUniverse types;
    ts::Compiler compiler{types};
    engine::Engine* eng;
    nats::NatsClient natsClient;
    nats::NatsDispatcher natsDispatcher;
    bridge::AppContext appCtx{};
    ts::VMTarget target;
    ts::NRTVM* nrtvm = nullptr;
    ts::ModuleCompiler* moduleCompiler = nullptr;
    FILE* devnull = nullptr;

    NatsVMTestEnv() {
        bridge::registerAudioEngineFFI(compiler);
        bridge::registerNatsFFI(compiler);
        bridge::registerClockFFI(compiler);

        eng = makeTestEngine();

        target = compiler.createTarget();
        nrtvm = new ts::NRTVM(16 * 1024 * 1024, types, target);
        // Hermetic: only MODULES_DIR -- $TZPL_PATH is intentionally not composed
        // in (ModuleCompiler no longer reads the environment; see module_paths.hpp).
        moduleCompiler = new ts::ModuleCompiler(compiler, {MODULES_DIR, LANG_MODULES_DIR});

        natsDispatcher.setEngine(eng);
        natsDispatcher.setClient(&natsClient);
        nats::registerEngineHandlers(natsDispatcher);

        appCtx.engine = eng;
        appCtx.nrtvm = nrtvm;
        appCtx.compiler = &compiler;
        appCtx.moduleCompiler = moduleCompiler;
        appCtx.target = target;
        appCtx.natsClient = &natsClient;
        appCtx.natsDispatcher = &natsDispatcher;

        bridge::setAppContextOnVM(&nrtvm->vm, &appCtx);
        bridge::registerVMNatsHandlers(natsDispatcher, appCtx);

        devnull = fopen("/dev/null", "w");
        nrtvm->vm.setPrintOutput(devnull);

        natsClient.connect("nats://127.0.0.1:4222");
        natsDispatcher.subscribeAll(natsClient);
    }

    bool eval(const char* source) {
        auto result = nrtvm->compileAndInstall(
            compiler, source, "<test>", target, moduleCompiler);
        if (result.success && result.mainBlock) {
            nrtvm->execute(result.mainBlock);
        }
        for (auto const& e : result.errors) std::print("    {}\n", e.message);
        return result.success;
    }

    void capturePrint(FILE* f) {
        nrtvm->vm.setPrintOutput(f);
    }

    ~NatsVMTestEnv() {
        natsDispatcher.unsubscribeAll();
        natsClient.disconnect();
        if (devnull) fclose(devnull);
        delete moduleCompiler;
        delete nrtvm;
        engine::freeEngine(eng);
    }
};

// ---------------------------------------------------------------------------
// VM NATS handler tests
// ---------------------------------------------------------------------------


// The nodes silo 0 holds, by id, with the arguments each was made with.
static std::map<engine::i64, std::vector<engine::i64>> liveNodes(engine::Engine* eng) {
    engine::GraphDesc g;
    engine::getGraphDesc(eng, 0, g);
    std::map<engine::i64, std::vector<engine::i64>> out;
    for (auto const& n : g.nodes) out[n.nodeID] = n.args;
    return out;
}

// Dispatched locally: no server needed.
static void test_newnode_args_and_values() {
    std::print("Test: engine.newNode takes instantiation arguments and initial values\n");

    engine::Engine* eng = makeTestEngine();
    engine::createPassArgsNode(eng);

    nats::NatsDispatcher dispatcher;
    dispatcher.setEngine(eng);
    nats::registerEngineHandlers(dispatcher);
    auto send = [&](char const* payload) {
        dispatcher.dispatch("engine.newNode", payload, static_cast<int>(std::strlen(payload)), "");
    };
    send("sinosc 700");
    send("passN 701 3 2");
    send("passN 702 3 in 0.5 0.25 1");
    send("sinosc 703 freq 330 amp 0.1");
    send("sinosc 704 nosuch 1");    // no input of that name: refused

    auto nodes = liveNodes(eng);
    check(nodes.count(700) && nodes[700].empty(), "newNode def id: a node with no arguments");
    check(nodes.count(701) && nodes[701] == std::vector<engine::i64>{3, 2},
          "newNode def id 3 2: arguments by position");
    check(nodes.count(702) && nodes[702] == std::vector<engine::i64>{3, 1},
          "newNode def id 3 in 0.5 0.25 1: arguments (rows defaults to 1), then values");
    check(nodes.count(703), "newNode def id freq 330 amp 0.1: values only");
    check(!nodes.count(704), "newNode with an unknown input name is refused");

    engine::freeEngine(eng);
}

static void test_tzpl_eval() {
    std::print("Test: tzpl.eval compiles and executes source via NATS\n");

    NatsVMTestEnv env;

    char tmpPath[] = "/tmp/tzpl_test_nats_eval_XXXXXX";
    int fd = mkstemp(tmpPath);
    FILE* capture = fdopen(fd, "w+");
    env.capturePrint(capture);

    // Send source code via NATS
    env.natsClient.publish("tzpl.eval", "println(42 * 2);");

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    fflush(capture);
    fseek(capture, 0, SEEK_END);
    long len = ftell(capture);
    fseek(capture, 0, SEEK_SET);
    std::string output(len, '\0');
    fread(output.data(), 1, len, capture);
    fclose(capture);
    unlink(tmpPath);

    check(output.find("84") != std::string::npos,
          "eval produced correct output '84'");
}

static void test_ffi_registration() {
    std::print("Test: NATS FFI functions register and compile\n");

    NatsVMTestEnv env;

    const char* source = R"(
        import nats.*;
        let connected = natsIsConnected();
        let url = natsUrl();
    )";

    bool ok = env.eval(source);
    check(ok, "NATS FFI functions compile and execute");
}

static void test_onMessage_handler() {
    std::print("Test: nats.onMessage registers and invokes no-arg handler\n");

    NatsVMTestEnv env;

    bool ok = env.eval(R"(
        import nats.*;
        var `triggered Int = 0;
        onMessage("test.fire", fn() { `triggered = 1; });
    )");
    check(ok, "onMessage handler registration compiles");

    // Re-subscribe to pick up the new handler
    env.natsDispatcher.subscribeAll(env.natsClient);

    // Send message to trigger the handler
    env.natsClient.publish("test.fire", "");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    char tmpPath[] = "/tmp/tzpl_test_nats_onmsg_XXXXXX";
    int fd = mkstemp(tmpPath);
    FILE* capture = fdopen(fd, "w+");
    env.capturePrint(capture);

    env.eval("println(`triggered);");

    fflush(capture);
    fseek(capture, 0, SEEK_END);
    long len = ftell(capture);
    fseek(capture, 0, SEEK_SET);
    std::string output(len, '\0');
    fread(output.data(), 1, len, capture);
    fclose(capture);
    unlink(tmpPath);

    check(output.find("1") != std::string::npos,
          "handler was invoked (dynamic var set to 1)");
}

static void test_onMessageS_handler() {
    std::print("Test: nats.onMessageS receives string payload\n");

    NatsVMTestEnv env;

    bool ok = env.eval(R"(
        import nats.*;
        var `received_str String = "";
        onMessageS("test.strval", fn(s String) { `received_str = s; });
    )");
    check(ok, "onMessageS handler registration compiles");

    env.natsDispatcher.subscribeAll(env.natsClient);

    env.natsClient.publish("test.strval", "hello nats");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    char tmpPath[] = "/tmp/tzpl_test_nats_oms_XXXXXX";
    int fd = mkstemp(tmpPath);
    FILE* capture = fdopen(fd, "w+");
    env.capturePrint(capture);

    env.eval("println(`received_str);");

    fflush(capture);
    fseek(capture, 0, SEEK_END);
    long len = ftell(capture);
    fseek(capture, 0, SEEK_SET);
    std::string output(len, '\0');
    fread(output.data(), 1, len, capture);
    fclose(capture);
    unlink(tmpPath);

    check(output.find("hello nats") != std::string::npos,
          "handler received string payload 'hello nats'");
}

static void test_publish_from_tzpl() {
    std::print("Test: natsPub sends message from Tzopilotl\n");

    NatsVMTestEnv env;

    // Set up a C++ subscriber to receive
    std::atomic<bool> received{false};
    std::string receivedData;
    env.natsDispatcher.addHandler("test.from_tzpl",
        [&](const char*, const char* data, int len, const char*) {
            receivedData = std::string(data, len);
            received = true;
        });
    env.natsDispatcher.subscribeAll(env.natsClient);

    bool ok = env.eval(R"(
        import nats.*;
        natsPub("test.from_tzpl", "from tzopilotl");
    )");
    check(ok, "natsPub compiles and executes");

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    check(received.load(), "C++ subscriber received message from Tzopilotl");
    check(receivedData == "from tzopilotl", "received correct payload");
}

static void test_removeHandler() {
    std::print("Test: nats.removeHandler unregisters a handler\n");

    NatsVMTestEnv env;

    bool ok = env.eval(R"(
        import nats.*;
        var `remove_count Int = 0;
        onMessage("test.removeme", fn() { `remove_count = `remove_count + 1; });
    )");
    check(ok, "handler registration compiles");

    env.natsDispatcher.subscribeAll(env.natsClient);

    // Fire once
    env.natsClient.publish("test.removeme", "");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Remove the handler
    env.eval(R"(
        import nats.*;
        removeHandler("test.removeme");
    )");

    // Fire again -- should not increment
    env.natsClient.publish("test.removeme", "");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    char tmpPath[] = "/tmp/tzpl_test_nats_rm_XXXXXX";
    int fd = mkstemp(tmpPath);
    FILE* capture = fdopen(fd, "w+");
    env.capturePrint(capture);

    env.eval("println(`remove_count);");

    fflush(capture);
    fseek(capture, 0, SEEK_END);
    long len = ftell(capture);
    fseek(capture, 0, SEEK_SET);
    std::string output(len, '\0');
    fread(output.data(), 1, len, capture);
    fclose(capture);
    unlink(tmpPath);

    check(output.find("1") != std::string::npos && output.find("2") == std::string::npos,
          "handler fired once before removal, not after");
}

// ---------------------------------------------------------------------------
// Namespaced subject tests
// ---------------------------------------------------------------------------

static void test_namespaced_engine_command() {
    std::print("Test: namespaced engine command via engines.{{name}}.*\n");

    engine::Engine* eng = makeTestEngine();

    nats::NatsClient client;
    client.connect("nats://127.0.0.1:4222");

    nats::NatsDispatcher dispatcher;
    dispatcher.setEngine(eng);
    dispatcher.setClient(&client);
    nats::registerEngineHandlers(dispatcher, "piano");
    dispatcher.subscribeAll(client);

    // Query via namespaced subject
    std::string reply = client.request("engines.piano.engine.isAudioRunning", "", 0, 1000);
    check(reply == "0", "engines.piano.engine.isAudioRunning returns 0");

    // Also verify flat subject still works
    reply = client.request("engine.isAudioRunning", "", 0, 1000);
    check(reply == "0", "flat engine.isAudioRunning still works alongside namespaced");

    dispatcher.unsubscribeAll();
    client.disconnect();
    engine::freeEngine(eng);
}

static void test_broadcast_engine_command() {
    std::print("Test: broadcast engine command via engines.all.*\n");

    engine::Engine* eng = makeTestEngine();

    nats::NatsClient client;
    client.connect("nats://127.0.0.1:4222");

    nats::NatsDispatcher dispatcher;
    dispatcher.setEngine(eng);
    dispatcher.setClient(&client);
    nats::registerEngineHandlers(dispatcher, "drums");
    dispatcher.subscribeAll(client);

    // Query via broadcast subject
    std::string reply = client.request("engines.all.engine.isAudioRunning", "", 0, 1000);
    check(reply == "0", "engines.all.engine.isAudioRunning reaches named engine");

    dispatcher.unsubscribeAll();
    client.disconnect();
    engine::freeEngine(eng);
}

static void test_namespaced_tzpl_eval() {
    std::print("Test: tzpl.eval via engines.{{name}}.tzpl.eval\n");

    // Reuse NatsVMTestEnv but with engine name
    ts::TypeUniverse types;
    ts::Compiler compiler(types);
    bridge::registerAudioEngineFFI(compiler);
    bridge::registerNatsFFI(compiler);
    bridge::registerClockFFI(compiler);

    engine::Engine* eng = makeTestEngine();
    auto target = compiler.createTarget();
    auto* nrtvm = new ts::NRTVM(16 * 1024 * 1024, types, target);
    // Hermetic: only MODULES_DIR -- $TZPL_PATH is intentionally not composed
    // in (ModuleCompiler no longer reads the environment; see module_paths.hpp).
    auto* moduleCompiler = new ts::ModuleCompiler(compiler, {MODULES_DIR, LANG_MODULES_DIR});

    nats::NatsClient natsClient;
    nats::NatsDispatcher natsDispatcher;
    natsDispatcher.setEngine(eng);
    natsDispatcher.setClient(&natsClient);
    nats::registerEngineHandlers(natsDispatcher, "synth1");

    bridge::AppContext appCtx{};
    appCtx.engine = eng;
    appCtx.nrtvm = nrtvm;
    appCtx.compiler = &compiler;
    appCtx.moduleCompiler = moduleCompiler;
    appCtx.target = target;
    appCtx.natsClient = &natsClient;
    appCtx.natsDispatcher = &natsDispatcher;
    appCtx.engineName = "synth1";

    bridge::setAppContextOnVM(&nrtvm->vm, &appCtx);
    bridge::registerVMNatsHandlers(natsDispatcher, appCtx, "synth1");

    char tmpPath[] = "/tmp/tzpl_test_nats_ns_eval_XXXXXX";
    int fd = mkstemp(tmpPath);
    FILE* capture = fdopen(fd, "w+");
    nrtvm->vm.setPrintOutput(capture);

    natsClient.connect("nats://127.0.0.1:4222");
    natsDispatcher.subscribeAll(natsClient);

    // Send eval via namespaced subject
    natsClient.publish("engines.synth1.tzpl.eval", "println(7 * 7);");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    fflush(capture);
    fseek(capture, 0, SEEK_END);
    long len = ftell(capture);
    fseek(capture, 0, SEEK_SET);
    std::string output(len, '\0');
    fread(output.data(), 1, len, capture);
    fclose(capture);
    unlink(tmpPath);

    check(output.find("49") != std::string::npos,
          "engines.synth1.tzpl.eval produced '49'");

    natsDispatcher.unsubscribeAll();
    natsClient.disconnect();
    delete moduleCompiler;
    delete nrtvm;
    engine::freeEngine(eng);
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------

int main() {
    std::print("=== NATS Integration Tests ===\n\n");

    test_newnode_args_and_values();     // local dispatch, no server

    if (!natsServerAvailable()) {
        std::print("NATS server not available on 127.0.0.1:4222.\n");
        std::print("Start one with: nats-server\n");
        std::print("Or install with: brew install nats-server\n\n");
        skip("all tests (no NATS server)");
        std::print("\n=== Results: {} passed, {} failed, {} skipped ===\n",
                   gTestsPassed, gTestsFailed, gTestsSkipped);
        return 0;  // Don't fail CI if no NATS server
    }

    test_connect_disconnect();
    test_publish_subscribe();
    test_request_reply();
    test_engine_commands();

    std::print("\n--- VM NATS Handler Tests ---\n\n");

    test_tzpl_eval();
    test_ffi_registration();
    test_onMessage_handler();
    test_onMessageS_handler();
    test_publish_from_tzpl();
    test_removeHandler();

    std::print("\n--- Namespaced Subject Tests ---\n\n");

    test_namespaced_engine_command();
    test_broadcast_engine_command();
    test_namespaced_tzpl_eval();

    std::print("\n=== Results: {} passed, {} failed, {} skipped ===\n",
               gTestsPassed, gTestsFailed, gTestsSkipped);
    return gTestsFailed > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
