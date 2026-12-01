#pragma once

// libhv includes <windows.h> on Windows; keep its min/max macros from breaking
// std::max in this translation unit.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#include "SimpleCommKitHttp.h"

#include <hv/HttpMessage.h>
#include <hv/herr.h>
#include <hv/hssl.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <string>

namespace SimpleCommKit::HttpDetail {

inline bool sslAvailable() {
    const char* backend = hssl_backend();
    return backend != nullptr && std::string(backend) != "nossl";
}

inline int timeoutSeconds(int timeout_ms) {
    if (timeout_ms <= 0) return 30;
    return std::max(1, (timeout_ms + 999) / 1000);
}

inline ErrorCode mapError(int ret) {
    switch (ret) {
    case ERR_CONNECT: return ErrorCodes::SimpleCommKitHttpConnectError;
    case ERR_SSL:
    case ERR_NEW_SSL_CTX:
    case ERR_NEW_SSL:
    case ERR_SSL_HANDSHAKE: return ErrorCodes::SimpleCommKitHttpTlsError;
    case ERR_TASK_TIMEOUT:
    case ETIMEDOUT: return ErrorCodes::SimpleCommKitHttpTimeout;
    case ERR_PARSE:
    case ERR_RESPONSE: return ErrorCodes::SimpleCommKitHttpResponseError;
    case ERR_REQUEST: return ErrorCodes::SimpleCommKitHttpRequestError;
    case ERR_INVALID_PARAM: return ErrorCodes::SimpleCommKitHttpInvalidArgument;
    default: return ErrorCodes::SimpleCommKitHttpRequestError;
    }
}

inline http_method methodFromString(const std::string& method) {
    std::string upper = method;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (upper == "GET") return HTTP_GET;
    if (upper == "POST") return HTTP_POST;
    if (upper == "PUT") return HTTP_PUT;
    if (upper == "DELETE") return HTTP_DELETE;
    if (upper == "HEAD") return HTTP_HEAD;
    if (upper == "OPTIONS") return HTTP_OPTIONS;
    return HTTP_GET;
}

inline std::string methodName(http_method method) {
    switch (method) {
    case HTTP_POST: return "POST";
    case HTTP_PUT: return "PUT";
    case HTTP_DELETE: return "DELETE";
    case HTTP_HEAD: return "HEAD";
    case HTTP_OPTIONS: return "OPTIONS";
    default: return "GET";
    }
}

inline std::string queryString(const hv::QueryParams& params) {
    std::string query;
    for (const auto& item : params) {
        if (!query.empty()) query.push_back('&');
        query += item.first;
        query.push_back('=');
        query += item.second;
    }
    return query;
}

inline std::string resolveLocation(const std::string& base, const std::string& location) {
    if (location.find("://") != std::string::npos) return location;
    const auto scheme_end = base.find("://");
    if (scheme_end == std::string::npos) return location;
    const auto authority_start = scheme_end + 3;
    auto path_start = base.find('/', authority_start);
    const std::string authority = base.substr(
        authority_start,
        (path_start == std::string::npos ? base.size() : path_start) - authority_start);
    if (location.rfind("//", 0) == 0)
        return base.substr(0, scheme_end + 1) + location;
    if (!location.empty() && location.front() == '/')
        return base.substr(0, scheme_end + 3) + authority + location;
    std::string dir = "/";
    if (path_start != std::string::npos) {
        auto path_end = base.find_first_of("?#", path_start);
        dir = base.substr(path_start, path_end - path_start);
        const auto slash = dir.rfind('/');
        dir = slash == std::string::npos ? "/" : dir.substr(0, slash + 1);
    }
    return base.substr(0, scheme_end + 3) + authority + dir + location;
}

inline bool parseProxy(const std::string& proxy, std::string& host, int& port, bool& https) {
    if (proxy.empty()) return false;
    std::string rest = proxy;
    https = false;
    if (rest.rfind("http://", 0) == 0) rest = rest.substr(7);
    else if (rest.rfind("https://", 0) == 0) { rest = rest.substr(8); https = true; }
    else return false;
    const auto slash = rest.find('/');
    if (slash != std::string::npos) rest = rest.substr(0, slash);
    const auto colon = rest.rfind(':');
    if (colon == std::string::npos) return false;
    host = rest.substr(0, colon);
    try { port = std::stoi(rest.substr(colon + 1)); } catch (...) { return false; }
    return !host.empty() && port > 0 && port <= 65535;
}

} // namespace SimpleCommKit::HttpDetail
