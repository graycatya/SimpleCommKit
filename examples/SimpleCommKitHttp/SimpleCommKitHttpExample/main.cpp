#include <SimpleCommKitHttp.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace SimpleCommKit;

namespace {

SimpleCommKitHttpServer g_server;

std::vector<uint8_t> bytes(const std::string& text) {
    return std::vector<uint8_t>(text.begin(), text.end());
}

std::string text(const std::vector<uint8_t>& data) {
    return std::string(data.begin(), data.end());
}

void handleRequest(const SimpleCommKitHttpServerRequest& request,
                   SimpleCommKitHttpServerResponse& response) {
    if (request.path == "/hello") {
        response.send(200, {{"Content-Type", "text/plain"}}, bytes("hello"));
    } else if (request.path == "/echo") {
        response.send(200, {{"Content-Type", "application/octet-stream"}}, request.body);
    } else if (request.path == "/stream") {
        response.setHeader("Content-Type", "text/plain");
        response.write(bytes("chunk-1;"));
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        response.write(bytes("chunk-2;"));
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        response.write(bytes("chunk-3"));
        response.end();
    } else if (request.path == "/redirect") {
        response.send(302, {{"Location", "/hello"}}, {});
    } else if (request.path == "/slow") {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        response.send(200, {{"Content-Type", "text/plain"}}, bytes("slow"));
    } else {
        response.send(404, {{"Content-Type", "text/plain"}}, bytes("not found"));
    }
}

void reportError(ErrorCode error) {
    std::cerr << "error: " << error << " ("
              << SimpleCommKitErrorMap::GetErrorDescription(error) << ")\n";
}

} // namespace

int main() {
    g_server.setCallback_OnError(reportError);
    g_server.setCallback_OnRequest(handleRequest);
    if (!g_server.start(18080)) {
        std::cerr << "server failed to start\n";
        return 1;
    }
    std::cout << "server listening on 18080\n";

    SimpleCommKitHttpClient client;
    client.setCallback_OnError(reportError);
    SimpleCommKitHttpResponse response;

    if (client.get("http://127.0.0.1:18080/hello", response)) {
        std::cout << "GET /hello -> " << response.status_code << " " << text(response.body) << "\n";
    }
    if (client.post("http://127.0.0.1:18080/echo", bytes("payload"),
                    "text/plain", response)) {
        std::cout << "POST /echo -> " << response.status_code << " " << text(response.body) << "\n";
    }
    if (client.get("http://127.0.0.1:18080/redirect", response)) {
        std::cout << "GET /redirect -> " << response.status_code
                  << " final=" << response.final_url << " body=" << text(response.body) << "\n";
    }

    SimpleCommKitHttpClient streamClient;
    streamClient.setCallback_OnError(reportError);
    std::string streamed;
    streamClient.setCallback_OnChunk([&streamed](const std::vector<uint8_t>& data, bool last) {
        if (!data.empty()) streamed.append(data.begin(), data.end());
        if (last) std::cout << "stream complete: " << streamed << "\n";
    });
    if (streamClient.get("http://127.0.0.1:18080/stream", response)) {
        std::cout << "GET /stream -> " << response.status_code
                  << " body-size=" << response.body.size() << "\n";
    }

    SimpleCommKitHttpRequest slow;
    slow.url = "http://127.0.0.1:18080/slow";
    slow.timeout_ms = 500;
    if (!client.request(slow, response)) {
        std::cout << "GET /slow timed out as expected\n";
    }

    std::atomic<bool> asyncDone{false};
    SimpleCommKitHttpClient asyncClient;
    asyncClient.setCallback_OnError(reportError);
    asyncClient.setCallback_OnResponse([&asyncDone](const SimpleCommKitHttpResponse& value) {
        std::cout << "async GET /hello -> " << value.status_code << "\n";
        asyncDone.store(true);
    });
    SimpleCommKitHttpRequest asyncRequest;
    asyncRequest.url = "http://127.0.0.1:18080/hello";
    if (asyncClient.requestAsync(asyncRequest)) {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!asyncDone.load() && std::chrono::steady_clock::now() < end)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::cout << "async result: " << (asyncDone.load() ? "received" : "timeout") << "\n";
    }

    g_server.stop();
    std::cout << "server stopped\n";
    return 0;
}
