#include "SimpleCommKitHttp.h"
#include "SimpleCommKitHttpCommon_p.h"

#include <hv/HttpServer.h>
#include <hv/HttpResponseWriter.h>
#include <hv/httpdef.h>

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace SimpleCommKit {

class SimpleCommKitHttpServerResponsePrivate
{
public:
    explicit SimpleCommKitHttpServerResponsePrivate(HttpResponseWriterPtr value)
        : writer(std::move(value)) {}

    HttpResponseWriterPtr writer;
    int status = 200;
    std::map<std::string, std::string> headers;
    bool begun = false;
    bool chunked = false;
    bool ended = false;

    void beginChunked() {
        if (begun) return;
        writer->Begin();
        writer->WriteStatus(static_cast<http_status>(status));
        for (const auto& header : headers) {
            if (header.first == "Content-Length" || header.first == "Transfer-Encoding") continue;
            writer->WriteHeader(header.first.c_str(), header.second.c_str());
        }
        writer->EndHeaders("Transfer-Encoding", "chunked");
        begun = true;
        chunked = true;
    }
};

SimpleCommKitHttpServerResponse::SimpleCommKitHttpServerResponse(
    std::unique_ptr<SimpleCommKitHttpServerResponsePrivate> impl)
    : d_ptr(std::move(impl))
{
}

SimpleCommKitHttpServerResponse::~SimpleCommKitHttpServerResponse() = default;

void SimpleCommKitHttpServerResponse::setStatus(int status_code)
{
    if (!d_ptr || d_ptr->begun) return;
    d_ptr->status = status_code;
}

void SimpleCommKitHttpServerResponse::setHeader(const std::string& name, const std::string& value)
{
    if (!d_ptr || d_ptr->begun) return;
    d_ptr->headers[name] = value;
}

void SimpleCommKitHttpServerResponse::write(const std::vector<uint8_t>& data)
{
    if (!d_ptr || d_ptr->ended) return;
    d_ptr->beginChunked();
    if (!data.empty())
        d_ptr->writer->WriteChunked(reinterpret_cast<const char*>(data.data()),
                                    static_cast<int>(data.size()));
}

void SimpleCommKitHttpServerResponse::write(const std::string& data)
{
    write(std::vector<uint8_t>(data.begin(), data.end()));
}

void SimpleCommKitHttpServerResponse::end()
{
    if (!d_ptr || d_ptr->ended) return;
    if (!d_ptr->begun) {
        send(d_ptr->status, d_ptr->headers, {});
        return;
    }
    d_ptr->ended = true;
    if (d_ptr->chunked) {
        if (d_ptr->writer->state == hv::HttpResponseWriter::SEND_CHUNKED)
            d_ptr->writer->End();
        else if (d_ptr->writer->state == hv::HttpResponseWriter::SEND_HEADER)
            d_ptr->writer->WriteChunked(nullptr, 0);
        return;
    }
    d_ptr->writer->End();
}

void SimpleCommKitHttpServerResponse::send(int status_code,
                                           const std::map<std::string, std::string>& headers,
                                           const std::vector<uint8_t>& body)
{
    if (!d_ptr || d_ptr->ended) return;
    d_ptr->ended = true;
    d_ptr->begun = true;
    d_ptr->writer->Begin();
    d_ptr->writer->WriteStatus(static_cast<http_status>(status_code));
    for (const auto& header : headers)
        d_ptr->writer->WriteHeader(header.first.c_str(), header.second.c_str());
    const bool emptyChunked = body.empty() && status_code != 204 && status_code != 304;
    if (!emptyChunked && headers.find("Content-Length") == headers.end()) {
        d_ptr->writer->WriteHeader("Content-Length", static_cast<int>(body.size()));
    }
    if (emptyChunked) d_ptr->writer->EndHeaders("Transfer-Encoding", "chunked");
    else d_ptr->writer->EndHeaders();
    if (!body.empty())
        d_ptr->writer->WriteBody(reinterpret_cast<const char*>(body.data()),
                                 static_cast<int>(body.size()));
    if (emptyChunked) d_ptr->writer->WriteChunked(nullptr, 0);
    else d_ptr->writer->End();
}

class SimpleCommKitHttpServerPrivate
{
public:
    hv::HttpService service;
    hv::HttpServer server{&service};
    std::atomic<bool> running{false};
    std::atomic<int> threads{4};
    bool tls = false;
    SimpleCommKitHttpTlsSetting tlsSetting;
    std::function<void(const SimpleCommKitHttpServerRequest&,
                       SimpleCommKitHttpServerResponse&)> onRequest;
    std::function<void(ErrorCode)> onError;
    std::mutex mutex;

    SimpleCommKitHttpServerPrivate() {
        service.processor = [this](const HttpRequestPtr& req, const HttpResponseWriterPtr& writer) {
            handle(req, writer);
        };
    }

    ~SimpleCommKitHttpServerPrivate() { stop(); }

    void handle(const HttpRequestPtr& req, const HttpResponseWriterPtr& writer) {
        std::function<void(const SimpleCommKitHttpServerRequest&,
                           SimpleCommKitHttpServerResponse&)> callback;
        {
            std::lock_guard<std::mutex> lock(mutex);
            callback = onRequest;
        }
        if (!callback) {
            SimpleCommKitHttpServerResponse response(
                std::make_unique<SimpleCommKitHttpServerResponsePrivate>(writer));
            response.send(404, {}, {});
            return;
        }
        SimpleCommKitHttpServerRequest request;
        request.method = http_method_str(req->method);
        request.path = req->path;
        request.query = HttpDetail::queryString(req->query_params);
        request.version = "HTTP/" + std::to_string(req->http_major) + "." + std::to_string(req->http_minor);
        request.remote_address = req->client_addr.ip;
        if (!request.remote_address.empty() && req->client_addr.port != 0)
            request.remote_address += ":" + std::to_string(req->client_addr.port);
        for (const auto& header : req->headers) request.headers[header.first] = header.second;
        request.body.assign(req->body.begin(), req->body.end());

        SimpleCommKitHttpServerResponse response(
            std::make_unique<SimpleCommKitHttpServerResponsePrivate>(writer));
        try {
            callback(request, response);
        } catch (...) {
            response.send(500, {}, {});
            return;
        }
        response.end();
    }

    void report(ErrorCode error) {
        std::function<void(ErrorCode)> callback;
        {
            std::lock_guard<std::mutex> lock(mutex);
            callback = onError;
        }
        if (callback) callback(error);
    }

    bool start(int port, const std::string& host) {
        if (port <= 0 || port > 65535) {
            report(ErrorCodes::SimpleCommKitHttpInvalidArgument);
            return false;
        }
        if (running.load()) return true;
        server.setHost(host.c_str());
        server.setThreadNum(threads.load());
        if (tls) {
            if (!HttpDetail::sslAvailable()) {
                report(ErrorCodes::SimpleCommKitHttpNotSupported);
                return false;
            }
            hssl_ctx_opt_t opt{};
            opt.crt_file = tlsSetting.crt_file.empty() ? nullptr : tlsSetting.crt_file.c_str();
            opt.key_file = tlsSetting.key_file.empty() ? nullptr : tlsSetting.key_file.c_str();
            opt.ca_file = tlsSetting.ca_file.empty() ? nullptr : tlsSetting.ca_file.c_str();
            opt.ca_path = tlsSetting.ca_path.empty() ? nullptr : tlsSetting.ca_path.c_str();
            opt.verify_peer = tlsSetting.verify_peer ? 1 : 0;
            opt.endpoint = HSSL_SERVER;
            server.setPort(-1, port);
            if (server.newSslCtx(&opt) != 0) {
                report(ErrorCodes::SimpleCommKitHttpTlsError);
                return false;
            }
        } else {
            server.setPort(port, -1);
        }
        const int result = server.start();
        if (result != 0) {
            report(ErrorCodes::SimpleCommKitHttpServerStartError);
            return false;
        }
        running.store(true);
        return true;
    }

    void stop() {
        if (!running.exchange(false)) return;
        server.stop();
    }
};

SimpleCommKitHttpServer::SimpleCommKitHttpServer()
    : d_ptr(std::make_unique<SimpleCommKitHttpServerPrivate>())
{
}

SimpleCommKitHttpServer::~SimpleCommKitHttpServer()
{
    d_ptr->stop();
}

bool SimpleCommKitHttpServer::enableTls(const SimpleCommKitHttpTlsSetting& setting)
{
    if (!HttpDetail::sslAvailable()) {
        d_ptr->report(ErrorCodes::SimpleCommKitHttpNotSupported);
        return false;
    }
    d_ptr->tls = true;
    d_ptr->tlsSetting = setting;
    return true;
}

bool SimpleCommKitHttpServer::start(int port, const std::string& host)
{
    return d_ptr->start(port, host);
}

void SimpleCommKitHttpServer::stop() { d_ptr->stop(); }
bool SimpleCommKitHttpServer::isRunning() const { return d_ptr->running.load(); }

void SimpleCommKitHttpServer::setThreadNum(int num)
{
    if (num > 0) d_ptr->threads.store(num);
}

void SimpleCommKitHttpServer::setCallback_OnRequest(
    std::function<void(const SimpleCommKitHttpServerRequest&,
                       SimpleCommKitHttpServerResponse&)> callback)
{
    std::lock_guard<std::mutex> lock(d_ptr->mutex);
    d_ptr->onRequest.swap(callback);
}

void SimpleCommKitHttpServer::setCallback_OnError(std::function<void(ErrorCode)> callback)
{
    std::lock_guard<std::mutex> lock(d_ptr->mutex);
    d_ptr->onError.swap(callback);
}

} // namespace SimpleCommKit
