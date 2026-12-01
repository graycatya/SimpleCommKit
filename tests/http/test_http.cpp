#include <SimpleCommKitHttp.h>

#include <atomic>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace SimpleCommKit;

namespace {

#define CHECK(test) do { if (!(test)) throw std::runtime_error("Check failed: " #test); } while (false)

std::vector<uint8_t> bytes(const std::string& text) {
    return std::vector<uint8_t>(text.begin(), text.end());
}

std::string text(const std::vector<uint8_t>& data) {
    return std::string(data.begin(), data.end());
}

SimpleCommKitHttpServer g_server;

void handleRequest(const SimpleCommKitHttpServerRequest& request,
                   SimpleCommKitHttpServerResponse& response) {
    if (request.path == "/hello") {
        response.send(200, {{"Content-Type", "text/plain"}}, bytes("hello"));
    } else if (request.path == "/echo") {
        response.send(200, {}, request.body);
    } else if (request.path == "/stream") {
        response.write(bytes("one;"));
        response.write(bytes("two;"));
        response.write(bytes("three"));
        response.end();
    } else if (request.path == "/redirect") {
        response.send(302, {{"Location", "/hello"}}, {});
    } else if (request.path == "/loop") {
        response.send(302, {{"Location", "/loop"}}, {});
    } else if (request.path == "/slow") {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        response.send(200, {}, bytes("slow"));
    } else {
        response.send(404, {}, {});
    }
}

template <class F>
bool waitFor(F predicate, int milliseconds = 3000) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    while (!predicate() && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return predicate();
}

void run() {
    g_server.setCallback_OnRequest(handleRequest);
    CHECK(g_server.start(18081));
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    std::atomic<ErrorCode> error{0};
    SimpleCommKitHttpClient client;
    client.setCallback_OnError([&error](ErrorCode code) { error.store(code); });

    SimpleCommKitHttpResponse response;
    CHECK(client.get("http://127.0.0.1:18081/hello", response));
    CHECK(response.status_code == 200);
    CHECK(text(response.body) == "hello");

    CHECK(client.post("http://127.0.0.1:18081/echo", bytes("payload"), "text/plain", response));
    CHECK(response.status_code == 200);
    CHECK(text(response.body) == "payload");

    CHECK(client.get("http://127.0.0.1:18081/redirect", response));
    CHECK(response.status_code == 200);
    CHECK(response.redirected);
    CHECK(text(response.body) == "hello");
    CHECK(response.final_url.find("/hello") != std::string::npos);

    error.store(0);
    SimpleCommKitHttpRequest loop;
    loop.url = "http://127.0.0.1:18081/loop";
    loop.max_redirects = 2;
    CHECK(!client.request(loop, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpRedirectError);

    SimpleCommKitHttpClient streamClient;
    std::vector<std::string> chunks;
    bool lastSeen = false;
    streamClient.setCallback_OnChunk([&chunks, &lastSeen](const std::vector<uint8_t>& data, bool last) {
        if (!data.empty()) chunks.push_back(text(data));
        if (last) lastSeen = true;
    });
    CHECK(streamClient.get("http://127.0.0.1:18081/stream", response));
    CHECK(response.status_code == 200);
    CHECK(response.body.empty());
    CHECK(chunks.size() >= 2);
    CHECK(lastSeen);

    error.store(0);
    SimpleCommKitHttpRequest slow;
    slow.url = "http://127.0.0.1:18081/slow";
    slow.timeout_ms = 500;
    CHECK(!client.request(slow, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpTimeout);

    error.store(0);
    SimpleCommKitHttpRequest badProxy;
    badProxy.url = "http://127.0.0.1:18081/hello";
    badProxy.proxy = "not-a-proxy";
    CHECK(!client.request(badProxy, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpInvalidArgument);

    // libhv has no CONNECT tunnelling: HTTPS through a proxy must fail instead
    // of silently sending the request in plaintext.
    error.store(0);
    SimpleCommKitHttpRequest httpsProxy;
    httpsProxy.url = "https://127.0.0.1:18081/hello";
    httpsProxy.proxy = "http://127.0.0.1:1";
    CHECK(!client.request(httpsProxy, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpNotSupported);

    error.store(0);
    SimpleCommKitHttpRequest invalid;
    invalid.url = "not-a-url";
    CHECK(!client.request(invalid, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpInvalidArgument);

    error.store(0);
    SimpleCommKitHttpRequest refused;
    refused.url = "http://127.0.0.1:1/hello";
    refused.timeout_ms = 2000;
    CHECK(!client.request(refused, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpConnectError);

    error.store(0);
    SimpleCommKitHttpRequest unresolved;
    unresolved.url = "http://simplecommkit.invalid/";
    unresolved.timeout_ms = 2000;
    CHECK(!client.request(unresolved, response));
    CHECK(error.load() == ErrorCodes::SimpleCommKitHttpResolveError);

    std::atomic<bool> asyncDone{false};
    std::atomic<int> asyncStatus{0};
    SimpleCommKitHttpClient asyncClient;
    asyncClient.setCallback_OnResponse([&](const SimpleCommKitHttpResponse& value) {
        asyncStatus.store(value.status_code);
        asyncDone.store(true);
    });
    SimpleCommKitHttpRequest asyncRequest;
    asyncRequest.url = "http://127.0.0.1:18081/hello";
    CHECK(asyncClient.requestAsync(asyncRequest));
    CHECK(waitFor([&] { return asyncDone.load(); }));
    CHECK(asyncStatus.load() == 200);

    std::atomic<ErrorCode> cancelError{0};
    std::atomic<bool> cancelDone{false};
    SimpleCommKitHttpClient cancelClient;
    cancelClient.setCallback_OnError([&](ErrorCode code) {
        cancelError.store(code);
        cancelDone.store(true);
    });
    SimpleCommKitHttpRequest cancelRequest;
    cancelRequest.url = "http://127.0.0.1:18081/slow";
    CHECK(cancelClient.requestAsync(cancelRequest));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    cancelClient.cancel();
    CHECK(waitFor([&] { return cancelDone.load(); }));
    CHECK(cancelError.load() == ErrorCodes::SimpleCommKitHttpCancelled);

    const char* tlsCrt = std::getenv("HTTP_TEST_TLS_CRT");
    const char* tlsKey = std::getenv("HTTP_TEST_TLS_KEY");
    if (tlsCrt && tlsKey) {
        SimpleCommKitHttpServer tlsServer;
        tlsServer.setCallback_OnRequest(handleRequest);
        SimpleCommKitHttpTlsSetting tlsSetting;
        tlsSetting.crt_file = tlsCrt;
        tlsSetting.key_file = tlsKey;
        if (tlsServer.enableTls(tlsSetting)) {
            CHECK(tlsServer.start(18083));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            SimpleCommKitHttpClient tlsClient;
            SimpleCommKitHttpTlsSetting clientTls;
            clientTls.ca_file = tlsCrt;
            clientTls.verify_peer = std::getenv("HTTP_TEST_TLS_NO_VERIFY") == nullptr;
            tlsClient.setTls(clientTls);
            CHECK(tlsClient.get("https://127.0.0.1:18083/hello", response));
            CHECK(response.status_code == 200);
            CHECK(text(response.body) == "hello");

            std::atomic<ErrorCode> tlsError{0};
            SimpleCommKitHttpClient strictClient;
            strictClient.setCallback_OnError([&tlsError](ErrorCode code) { tlsError.store(code); });
            SimpleCommKitHttpTlsSetting strictSetting;
            strictSetting.verify_peer = true;
            strictClient.setTls(strictSetting);
            CHECK(!strictClient.get("https://127.0.0.1:18083/hello", response));
            CHECK(tlsError.load() == ErrorCodes::SimpleCommKitHttpTlsError);
            tlsServer.stop();
        }
    }

    g_server.stop();
}

} // namespace

int main() {
    try {
        run();
        std::cout << "HTTP tests passed\n";
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << "HTTP tests failed: " << failure.what() << "\n";
        return 1;
    }
}
