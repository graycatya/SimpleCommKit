#pragma once

#include <SimpleCommKitErrorMap.hpp>
#include "SimpleCommKitExport.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace SimpleCommKit {

// ---------------------------------------------------------------------------
// Shared types
// ---------------------------------------------------------------------------

struct SimpleCommKitHttpTlsSetting {
    std::string crt_file;      // certificate file path (client cert / server cert)
    std::string key_file;      // private key file path
    std::string ca_file;       // CA certificate file (verify peer)
    std::string ca_path;       // CA certificates directory
    bool        verify_peer = false; // whether to verify the peer's certificate
};

struct SimpleCommKitHttpRequest {
    std::string method = "GET";
    std::string url;
    std::map<std::string, std::string> headers;
    std::vector<uint8_t> body;
    int  timeout_ms = 30000;   // rounded up to 1 second by the backend
    int  max_redirects = 5;    // 0 disables redirects; follow_redirects also gates this
    bool follow_redirects = true;
    std::string proxy;         // http://host:port or https://host:port; empty = default
};

struct SimpleCommKitHttpResponse {
    int status_code = 0;
    std::string status_message;
    std::map<std::string, std::string> headers;
    std::vector<uint8_t> body;
    std::string final_url;
    bool redirected = false;
};

struct SimpleCommKitHttpServerRequest {
    std::string method;
    std::string path;
    std::string query;
    std::string version;
    std::string remote_address;
    std::map<std::string, std::string> headers;
    std::vector<uint8_t> body;
};

// ---------------------------------------------------------------------------
// HTTP client
// ---------------------------------------------------------------------------

SIMPLECOMMKIT_DECLARE_PRIVATE_CLASS(SimpleCommKitHttpClient)

class SIMPLECOMMKIT_API SimpleCommKitHttpClient
{
    SIMPLECOMMKIT_DECLARE_PRIVATE(SimpleCommKitHttpClient)
public:
    SimpleCommKitHttpClient();
    ~SimpleCommKitHttpClient();

    // Synchronous request. Returns false and reports an error code on failure.
    // Only one request may be in flight per instance.
    bool request(const SimpleCommKitHttpRequest& request, SimpleCommKitHttpResponse& response);
    bool get(const std::string& url, SimpleCommKitHttpResponse& response);
    bool post(const std::string& url, const std::vector<uint8_t>& body,
              const std::string& content_type, SimpleCommKitHttpResponse& response);

    // Asynchronous request; completion arrives through the response/error callbacks.
    bool requestAsync(const SimpleCommKitHttpRequest& request);
    void cancel();
    bool isBusy() const;
    void close();

    // TLS configuration used by subsequent requests.
    void setTls(const SimpleCommKitHttpTlsSetting& setting);
    void enableTls(bool verify_peer = true); // built-in trust store, no custom certs
    void setDefaultProxy(const std::string& proxy);

    // OnChunk receives body chunks; last=true ends the stream. When set, the
    // response body is not accumulated and OnResponse carries an empty body.
    void setCallback_OnResponse(std::function<void(const SimpleCommKitHttpResponse&)> callback);
    void setCallback_OnChunk(std::function<void(const std::vector<uint8_t>& data, bool last)> callback);
    void setCallback_OnError(std::function<void(ErrorCode)> callback);

private:
    std::unique_ptr<SimpleCommKitHttpClientPrivate> d_ptr;
};

// ---------------------------------------------------------------------------
// HTTP server
// ---------------------------------------------------------------------------

class SimpleCommKitHttpServerResponsePrivate;

class SIMPLECOMMKIT_API SimpleCommKitHttpServerResponse
{
public:
    ~SimpleCommKitHttpServerResponse();

    void setStatus(int status_code);
    void setHeader(const std::string& name, const std::string& value);
    // Chunked streaming write; the first call sends status and headers.
    void write(const std::vector<uint8_t>& data);
    void write(const std::string& data);
    void end();
    // Complete response in one call (Content-Length is filled when absent).
    void send(int status_code, const std::map<std::string, std::string>& headers,
              const std::vector<uint8_t>& body);

private:
    friend class SimpleCommKitHttpServer;
    friend class SimpleCommKitHttpServerPrivate;
    explicit SimpleCommKitHttpServerResponse(std::unique_ptr<SimpleCommKitHttpServerResponsePrivate> impl);
    std::unique_ptr<SimpleCommKitHttpServerResponsePrivate> d_ptr;
};

SIMPLECOMMKIT_DECLARE_PRIVATE_CLASS(SimpleCommKitHttpServer)

class SIMPLECOMMKIT_API SimpleCommKitHttpServer
{
    SIMPLECOMMKIT_DECLARE_PRIVATE(SimpleCommKitHttpServer)
public:
    SimpleCommKitHttpServer();
    ~SimpleCommKitHttpServer();

    // TLS must be configured before start(); the server then listens HTTPS only.
    bool enableTls(const SimpleCommKitHttpTlsSetting& setting);

    bool start(int port, const std::string& host = "0.0.0.0");
    void stop();
    bool isRunning() const;
    void setThreadNum(int num);

    // The callback runs on a libhv worker thread. Response is callback-scoped;
    // call end()/send() before returning.
    void setCallback_OnRequest(
        std::function<void(const SimpleCommKitHttpServerRequest&,
                           SimpleCommKitHttpServerResponse&)> callback);
    void setCallback_OnError(std::function<void(ErrorCode)> callback);

private:
    std::unique_ptr<SimpleCommKitHttpServerPrivate> d_ptr;
};

} // namespace SimpleCommKit
