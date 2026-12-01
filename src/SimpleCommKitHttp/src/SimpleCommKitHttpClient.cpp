#include "SimpleCommKitHttp.h"
#include "SimpleCommKitHttpCommon_p.h"

#include <hv/HttpClient.h>
#include <hv/herr.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <sstream>
#include <thread>
#include <utility>

namespace SimpleCommKit {
namespace {

struct ChunkSink {
    std::function<void(const std::vector<uint8_t>&, bool)> callback;
    bool lastSent = false;
    bool suppress = false;
    void emit(const char* data, size_t size, bool last) {
        if (!callback || suppress) return;
        if (size != 0) {
            std::vector<uint8_t> chunk(reinterpret_cast<const uint8_t*>(data),
                                       reinterpret_cast<const uint8_t*>(data) + size);
            callback(chunk, false);
        }
        if (last && !lastSent) {
            lastSent = true;
            callback({}, true);
        }
    }
};

bool isRedirect(int status) {
    return status == 301 || status == 302 || status == 303 || status == 307 || status == 308;
}

bool redirectChangesToGet(int status) {
    return status == 303 || status == 301 || status == 302;
}

} // namespace

class SimpleCommKitHttpClientPrivate
{
public:
    SimpleCommKitHttpClientPrivate() = default;
    ~SimpleCommKitHttpClientPrivate() { close(); }

    bool request(const SimpleCommKitHttpRequest& request, SimpleCommKitHttpResponse& response) {
        bool expected = false;
        if (!busy.compare_exchange_strong(expected, true)) {
            report(ErrorCodes::SimpleCommKitHttpBusy);
            return false;
        }
        cancelled.store(false);
        auto chunk = chunkCallback();
        ErrorCode error = ErrorCodes::SimpleCommKitHttpSuccess;
        bool ok = perform(request, response, chunk, error);
        busy.store(false);
        if (!ok) report(error);
        return ok;
    }

    bool requestAsync(const SimpleCommKitHttpRequest& request) {
        bool expected = false;
        if (!busy.compare_exchange_strong(expected, true)) {
            report(ErrorCodes::SimpleCommKitHttpBusy);
            return false;
        }
        cancelled.store(false);
        if (worker.joinable()) worker.join();
        worker = std::thread([this, request] {
            auto chunk = chunkCallback();
            SimpleCommKitHttpResponse response;
            ErrorCode error = ErrorCodes::SimpleCommKitHttpSuccess;
            const bool ok = perform(request, response, chunk, error);
            if (ok) {
                auto callback = responseCallback();
                if (callback) callback(response);
            } else {
                report(error);
            }
            busy.store(false);
        });
        return true;
    }

    void cancel() {
        cancelled.store(true);
        std::lock_guard<std::mutex> lock(clientMutex);
        if (client) http_client_close(client);
    }

    bool isBusy() const { return busy.load(); }

    void close() {
        cancelled.store(true);
        {
            std::lock_guard<std::mutex> lock(clientMutex);
            if (client) http_client_close(client);
        }
        if (worker.joinable()) {
            if (worker.get_id() == std::this_thread::get_id()) worker.detach();
            else worker.join();
        }
    }

    void setTls(const SimpleCommKitHttpTlsSetting& value) {
        std::lock_guard<std::mutex> lock(configMutex);
        tls = value;
        tlsEnabled = true;
    }

    void setDefaultProxy(const std::string& value) {
        std::lock_guard<std::mutex> lock(configMutex);
        defaultProxy = value;
    }

    void setResponseCallback(std::function<void(const SimpleCommKitHttpResponse&)> callback) {
        std::lock_guard<std::mutex> lock(callbackMutex);
        onResponse.swap(callback);
    }
    void setChunkCallback(std::function<void(const std::vector<uint8_t>&, bool)> callback) {
        std::lock_guard<std::mutex> lock(callbackMutex);
        onChunk.swap(callback);
    }
    void setErrorCallback(std::function<void(ErrorCode)> callback) {
        std::lock_guard<std::mutex> lock(callbackMutex);
        onError.swap(callback);
    }

    std::function<void(const SimpleCommKitHttpResponse&)> responseCallback() {
        std::lock_guard<std::mutex> lock(callbackMutex);
        return onResponse;
    }
    std::function<void(const std::vector<uint8_t>&, bool)> chunkCallback() {
        std::lock_guard<std::mutex> lock(callbackMutex);
        return onChunk;
    }

private:
    void report(ErrorCode error) {
        std::function<void(ErrorCode)> callback;
        {
            std::lock_guard<std::mutex> lock(callbackMutex);
            callback = onError;
        }
        if (callback) callback(error);
    }

    bool perform(const SimpleCommKitHttpRequest& request,
                 SimpleCommKitHttpResponse& response,
                 const std::function<void(const std::vector<uint8_t>&, bool)>& chunk,
                 ErrorCode& error) {
        if (request.url.empty() || request.method.empty()) {
            error = ErrorCodes::SimpleCommKitHttpInvalidArgument;
            return false;
        }
        const auto scheme = request.url.find("://");
        if (scheme == std::string::npos || scheme == 0) {
            error = ErrorCodes::SimpleCommKitHttpInvalidArgument;
            return false;
        }

        std::string url = request.url;
        std::string method = request.method;
        std::vector<uint8_t> body = request.body;
        std::map<std::string, std::string> headers = request.headers;
        int redirects = 0;
        std::string proxy;
        bool tlsConfigured = false;
        SimpleCommKitHttpTlsSetting tlsSetting;
        {
            std::lock_guard<std::mutex> lock(configMutex);
            proxy = request.proxy.empty() ? defaultProxy : request.proxy;
            tlsConfigured = tlsEnabled;
            tlsSetting = tls;
        }

        std::string proxyHost;
        int proxyPort = 0;
        bool proxyHttps = false;
        if (!proxy.empty() &&
            !HttpDetail::parseProxy(proxy, proxyHost, proxyPort, proxyHttps)) {
            error = ErrorCodes::SimpleCommKitHttpInvalidArgument;
            return false;
        }
        (void)proxyHttps;

        while (true) {
            if (cancelled.load()) {
                error = ErrorCodes::SimpleCommKitHttpCancelled;
                return false;
            }
            HttpRequest outgoing;
            outgoing.url = url;
            outgoing.AllowRedirect(false);
            outgoing.method = HttpDetail::methodFromString(method);
            outgoing.ParseUrl();
            if (outgoing.host.empty()) {
                error = ErrorCodes::SimpleCommKitHttpInvalidArgument;
                return false;
            }
            if (outgoing.IsHttps() && !proxy.empty()) {
                // libhv's built-in client does not implement CONNECT tunnelling;
                // sending an HTTPS URL through a proxy would go out in plaintext.
                error = ErrorCodes::SimpleCommKitHttpNotSupported;
                return false;
            }
            const std::string& connectHost = proxy.empty() ? outgoing.host : proxyHost;
            const int connectPort = proxy.empty() ? outgoing.port : proxyPort;
            if (!HttpDetail::resolveHost(connectHost, connectPort)) {
                error = ErrorCodes::SimpleCommKitHttpResolveError;
                return false;
            }
            outgoing.timeout = static_cast<uint16_t>(HttpDetail::timeoutSeconds(request.timeout_ms));
            outgoing.connect_timeout = outgoing.timeout;
            outgoing.retry_count = 0;
            for (const auto& header : headers)
                outgoing.SetHeader(header.first.c_str(), header.second);
            if (headers.find("User-Agent") == headers.end())
                outgoing.SetHeader("User-Agent", "SimpleCommKit/0.1");
            outgoing.body.assign(body.begin(), body.end());

            HttpResponse incoming;
            ChunkSink sink{chunk, false, false};
            if (chunk) {
                outgoing.http_cb = [&sink, &incoming, &request](HttpMessage*, http_parser_state state,
                                                               const char* data, size_t size) {
                    if (state == HP_HEADERS_COMPLETE && request.follow_redirects &&
                        request.max_redirects > 0 && isRedirect(static_cast<int>(incoming.status_code)))
                        sink.suppress = true;
                    if (state == HP_BODY) sink.emit(data, size, false);
                    else if (state == HP_MESSAGE_COMPLETE) sink.emit(nullptr, 0, true);
                };
            }

            http_client_t* client = http_client_new();
            if (!client) {
                error = ErrorCodes::SimpleCommKitHttpRequestError;
                return false;
            }
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                this->client = client;
            }
            http_client_set_timeout(client, outgoing.timeout);

            if (!proxy.empty()) {
                http_client_set_http_proxy(client, proxyHost.c_str(), proxyPort);
                http_client_set_https_proxy(client, proxyHost.c_str(), proxyPort);
            }

            if (outgoing.IsHttps()) {
                if (!HttpDetail::sslAvailable()) {
                    {
                        std::lock_guard<std::mutex> lock(clientMutex);
                        if (this->client == client) this->client = nullptr;
                    }
                    http_client_del(client);
                    error = ErrorCodes::SimpleCommKitHttpNotSupported;
                    return false;
                }
                if (tlsConfigured) {
                    hssl_ctx_opt_t opt{};
                    opt.crt_file = tlsSetting.crt_file.empty() ? nullptr : tlsSetting.crt_file.c_str();
                    opt.key_file = tlsSetting.key_file.empty() ? nullptr : tlsSetting.key_file.c_str();
                    opt.ca_file = tlsSetting.ca_file.empty() ? nullptr : tlsSetting.ca_file.c_str();
                    opt.ca_path = tlsSetting.ca_path.empty() ? nullptr : tlsSetting.ca_path.c_str();
                    opt.verify_peer = tlsSetting.verify_peer ? 1 : 0;
                    opt.endpoint = HSSL_CLIENT;
                    if (http_client_new_ssl_ctx(client, &opt) != 0) {
                        {
                            std::lock_guard<std::mutex> lock(clientMutex);
                            if (this->client == client) this->client = nullptr;
                        }
                        http_client_del(client);
                        error = ErrorCodes::SimpleCommKitHttpTlsError;
                        return false;
                    }
                }
            }

            const int result = http_client_send(client, &outgoing, &incoming);
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                if (this->client == client) this->client = nullptr;
            }
            http_client_del(client);

            if (cancelled.load()) {
                error = ErrorCodes::SimpleCommKitHttpCancelled;
                return false;
            }
            if (result != 0) {
                error = HttpDetail::mapError(result, outgoing.IsHttps());
                return false;
            }
            if (chunk && !sink.suppress && !sink.lastSent) sink.emit(nullptr, 0, true);

            response.status_code = static_cast<int>(incoming.status_code);
            if (const char* message = incoming.status_message()) response.status_message = message;
            response.headers.clear();
            for (const auto& header : incoming.headers)
                response.headers[header.first] = header.second;
            response.body.assign(incoming.body.begin(), incoming.body.end());
            response.final_url = url;
            response.redirected = redirects > 0;

            const bool redirect = request.follow_redirects && isRedirect(response.status_code);
            const auto location = response.headers.find("Location");
            if (!redirect || location == response.headers.end() || location->second.empty())
                return true;
            if (request.max_redirects <= 0) return true;
            if (redirects >= request.max_redirects) {
                error = ErrorCodes::SimpleCommKitHttpRedirectError;
                return false;
            }
            url = HttpDetail::resolveLocation(url, location->second);
            if (redirectChangesToGet(response.status_code) &&
                HttpDetail::methodFromString(method) != HTTP_GET &&
                HttpDetail::methodFromString(method) != HTTP_HEAD) {
                method = "GET";
                body.clear();
                headers.erase("Content-Type");
                headers.erase("Content-Length");
            }
            ++redirects;
        }
    }

    mutable std::mutex callbackMutex;
    std::function<void(const SimpleCommKitHttpResponse&)> onResponse;
    std::function<void(const std::vector<uint8_t>&, bool)> onChunk;
    std::function<void(ErrorCode)> onError;

    mutable std::mutex configMutex;
    SimpleCommKitHttpTlsSetting tls;
    bool tlsEnabled = false;
    std::string defaultProxy;

    std::mutex clientMutex;
    http_client_t* client = nullptr;
    std::atomic<bool> busy{false};
    std::atomic<bool> cancelled{false};
    std::thread worker;
};

SimpleCommKitHttpClient::SimpleCommKitHttpClient()
    : d_ptr(std::make_unique<SimpleCommKitHttpClientPrivate>())
{
}

SimpleCommKitHttpClient::~SimpleCommKitHttpClient()
{
    d_ptr->close();
}

bool SimpleCommKitHttpClient::request(const SimpleCommKitHttpRequest& request,
                                      SimpleCommKitHttpResponse& response)
{
    return d_ptr->request(request, response);
}

bool SimpleCommKitHttpClient::get(const std::string& url, SimpleCommKitHttpResponse& response)
{
    SimpleCommKitHttpRequest request;
    request.url = url;
    request.method = "GET";
    return d_ptr->request(request, response);
}

bool SimpleCommKitHttpClient::post(const std::string& url, const std::vector<uint8_t>& body,
                                   const std::string& content_type,
                                   SimpleCommKitHttpResponse& response)
{
    SimpleCommKitHttpRequest request;
    request.url = url;
    request.method = "POST";
    request.body = body;
    if (!content_type.empty()) request.headers["Content-Type"] = content_type;
    return d_ptr->request(request, response);
}

bool SimpleCommKitHttpClient::requestAsync(const SimpleCommKitHttpRequest& request)
{
    return d_ptr->requestAsync(request);
}

void SimpleCommKitHttpClient::cancel() { d_ptr->cancel(); }
bool SimpleCommKitHttpClient::isBusy() const { return d_ptr->isBusy(); }
void SimpleCommKitHttpClient::close() { d_ptr->close(); }

void SimpleCommKitHttpClient::setTls(const SimpleCommKitHttpTlsSetting& setting)
{
    d_ptr->setTls(setting);
}

void SimpleCommKitHttpClient::enableTls(bool verify_peer)
{
    SimpleCommKitHttpTlsSetting setting;
    setting.verify_peer = verify_peer;
    d_ptr->setTls(setting);
}

void SimpleCommKitHttpClient::setDefaultProxy(const std::string& proxy)
{
    d_ptr->setDefaultProxy(proxy);
}

void SimpleCommKitHttpClient::setCallback_OnResponse(
    std::function<void(const SimpleCommKitHttpResponse&)> callback)
{
    d_ptr->setResponseCallback(std::move(callback));
}

void SimpleCommKitHttpClient::setCallback_OnChunk(
    std::function<void(const std::vector<uint8_t>&, bool)> callback)
{
    d_ptr->setChunkCallback(std::move(callback));
}

void SimpleCommKitHttpClient::setCallback_OnError(std::function<void(ErrorCode)> callback)
{
    d_ptr->setErrorCallback(std::move(callback));
}

} // namespace SimpleCommKit
