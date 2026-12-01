#include <pybind11/pybind11.h>
#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include <memory>
#include <string>
#include <vector>

#include <SimpleCommKitHttp.h>
#include <SimpleCommKitErrorMap.hpp>
#include <SimpleCommKitVersion.h>

namespace py = pybind11;
using namespace SimpleCommKit;

namespace {

std::vector<uint8_t> bytesToVector(const py::bytes& data) {
    std::string text = data;
    return std::vector<uint8_t>(text.begin(), text.end());
}

py::bytes vectorToBytes(const std::vector<uint8_t>& data) {
    return py::bytes(reinterpret_cast<const char*>(data.data()), data.size());
}

std::shared_ptr<py::object> holdCallback(py::function callback) {
    return {new py::object(std::move(callback)), [](py::object* object) {
        py::gil_scoped_acquire gil;
        delete object;
    }};
}

} // namespace

void wrap_http_tls_setting(py::module& m) {
    py::class_<SimpleCommKitHttpTlsSetting>(m, "HttpTlsSetting",
        "TLS configuration for HTTP client and server.")
        .def(py::init<>())
        .def_readwrite("crt_file", &SimpleCommKitHttpTlsSetting::crt_file)
        .def_readwrite("key_file", &SimpleCommKitHttpTlsSetting::key_file)
        .def_readwrite("ca_file", &SimpleCommKitHttpTlsSetting::ca_file)
        .def_readwrite("ca_path", &SimpleCommKitHttpTlsSetting::ca_path)
        .def_readwrite("verify_peer", &SimpleCommKitHttpTlsSetting::verify_peer);
}

void wrap_http_types(py::module& m) {
    py::class_<SimpleCommKitHttpRequest>(m, "HttpRequest",
        "HTTP request description.")
        .def(py::init<>())
        .def_readwrite("method", &SimpleCommKitHttpRequest::method)
        .def_readwrite("url", &SimpleCommKitHttpRequest::url)
        .def_readwrite("headers", &SimpleCommKitHttpRequest::headers)
        .def_readwrite("timeout_ms", &SimpleCommKitHttpRequest::timeout_ms)
        .def_readwrite("max_redirects", &SimpleCommKitHttpRequest::max_redirects)
        .def_readwrite("follow_redirects", &SimpleCommKitHttpRequest::follow_redirects)
        .def_readwrite("proxy", &SimpleCommKitHttpRequest::proxy)
        .def_property("body",
            [](const SimpleCommKitHttpRequest& request) { return vectorToBytes(request.body); },
            [](SimpleCommKitHttpRequest& request, py::bytes body) { request.body = bytesToVector(body); });

    py::class_<SimpleCommKitHttpResponse>(m, "HttpResponse",
        "HTTP response description.")
        .def(py::init<>())
        .def_readonly("status_code", &SimpleCommKitHttpResponse::status_code)
        .def_readonly("status_message", &SimpleCommKitHttpResponse::status_message)
        .def_readonly("headers", &SimpleCommKitHttpResponse::headers)
        .def_readonly("final_url", &SimpleCommKitHttpResponse::final_url)
        .def_readonly("redirected", &SimpleCommKitHttpResponse::redirected)
        .def_property_readonly("body",
            [](const SimpleCommKitHttpResponse& response) { return vectorToBytes(response.body); });

    py::class_<SimpleCommKitHttpServerRequest>(m, "HttpServerRequest",
        "Incoming HTTP server request.")
        .def_readonly("method", &SimpleCommKitHttpServerRequest::method)
        .def_readonly("path", &SimpleCommKitHttpServerRequest::path)
        .def_readonly("query", &SimpleCommKitHttpServerRequest::query)
        .def_readonly("version", &SimpleCommKitHttpServerRequest::version)
        .def_readonly("remote_address", &SimpleCommKitHttpServerRequest::remote_address)
        .def_readonly("headers", &SimpleCommKitHttpServerRequest::headers)
        .def_property_readonly("body",
            [](const SimpleCommKitHttpServerRequest& request) { return vectorToBytes(request.body); });
}

void wrap_http_client(py::module& m) {
    py::class_<SimpleCommKitHttpClient>(m, "HttpClient",
        "HTTP/HTTPS client.")
        .def(py::init<>())
        .def("request", [](SimpleCommKitHttpClient& self, const SimpleCommKitHttpRequest& request) {
                SimpleCommKitHttpResponse response;
                bool ok = false;
                {
                    py::gil_scoped_release release;
                    ok = self.request(request, response);
                }
                return py::make_tuple(ok, response);
            }, py::arg("request"))
        .def("get", [](SimpleCommKitHttpClient& self, const std::string& url) {
                SimpleCommKitHttpResponse response;
                bool ok = false;
                {
                    py::gil_scoped_release release;
                    ok = self.get(url, response);
                }
                return py::make_tuple(ok, response);
            }, py::arg("url"))
        .def("post", [](SimpleCommKitHttpClient& self, const std::string& url,
                        py::bytes body, const std::string& content_type) {
                auto payload = bytesToVector(body);
                SimpleCommKitHttpResponse response;
                bool ok = false;
                {
                    py::gil_scoped_release release;
                    ok = self.post(url, payload, content_type, response);
                }
                return py::make_tuple(ok, response);
            }, py::arg("url"), py::arg("body"),
            py::arg("content_type") = "application/octet-stream")
        .def("request_async", &SimpleCommKitHttpClient::requestAsync,
            py::arg("request"))
        .def("cancel", &SimpleCommKitHttpClient::cancel)
        .def("is_busy", &SimpleCommKitHttpClient::isBusy)
        .def("close", &SimpleCommKitHttpClient::close)
        .def("set_tls", &SimpleCommKitHttpClient::setTls, py::arg("setting"))
        .def("enable_tls", &SimpleCommKitHttpClient::enableTls,
            py::arg("verify_peer") = true)
        .def("set_default_proxy", &SimpleCommKitHttpClient::setDefaultProxy,
            py::arg("proxy"))
        .def("set_callback_on_response",
            [](SimpleCommKitHttpClient& self, py::function callback) {
                auto held = holdCallback(std::move(callback));
                self.setCallback_OnResponse([held](const SimpleCommKitHttpResponse& response) {
                    py::gil_scoped_acquire gil;
                    (*held)(response);
                });
            }, py::arg("callback"), py::keep_alive<1, 2>())
        .def("set_callback_on_chunk",
            [](SimpleCommKitHttpClient& self, py::function callback) {
                auto held = holdCallback(std::move(callback));
                self.setCallback_OnChunk([held](const std::vector<uint8_t>& data, bool last) {
                    py::gil_scoped_acquire gil;
                    (*held)(vectorToBytes(data), last);
                });
            }, py::arg("callback"), py::keep_alive<1, 2>())
        .def("set_callback_on_error",
            [](SimpleCommKitHttpClient& self, py::function callback) {
                auto held = holdCallback(std::move(callback));
                self.setCallback_OnError([held](ErrorCode code) {
                    py::gil_scoped_acquire gil;
                    (*held)(code);
                });
            }, py::arg("callback"), py::keep_alive<1, 2>());
}

void wrap_http_server(py::module& m) {
    py::class_<SimpleCommKitHttpServerResponse,
               std::unique_ptr<SimpleCommKitHttpServerResponse, py::nodelete>>(
        m, "HttpServerResponse", "Callback-scoped HTTP response writer.")
        .def("set_status", &SimpleCommKitHttpServerResponse::setStatus, py::arg("status_code"))
        .def("set_header", &SimpleCommKitHttpServerResponse::setHeader,
            py::arg("name"), py::arg("value"))
        .def("write", [](SimpleCommKitHttpServerResponse& self, py::bytes data) {
                self.write(bytesToVector(data));
            }, py::arg("data"))
        .def("end", &SimpleCommKitHttpServerResponse::end)
        .def("send", [](SimpleCommKitHttpServerResponse& self, int status,
                        const std::map<std::string, std::string>& headers, py::bytes body) {
                self.send(status, headers, bytesToVector(body));
            }, py::arg("status_code"), py::arg("headers"), py::arg("body"));

    py::class_<SimpleCommKitHttpServer>(m, "HttpServer", "HTTP/HTTPS server.")
        .def(py::init<>())
        .def("enable_tls", &SimpleCommKitHttpServer::enableTls, py::arg("setting"))
        .def("start", &SimpleCommKitHttpServer::start,
            py::arg("port"), py::arg("host") = "0.0.0.0")
        .def("stop", &SimpleCommKitHttpServer::stop)
        .def("is_running", &SimpleCommKitHttpServer::isRunning)
        .def("set_thread_num", &SimpleCommKitHttpServer::setThreadNum, py::arg("num"))
        .def("set_callback_on_request",
            [](SimpleCommKitHttpServer& self, py::function callback) {
                auto held = holdCallback(std::move(callback));
                self.setCallback_OnRequest(
                    [held](const SimpleCommKitHttpServerRequest& request,
                           SimpleCommKitHttpServerResponse& response) {
                        py::gil_scoped_acquire gil;
                        py::object writer = py::cast(&response, py::return_value_policy::reference);
                        (*held)(request, writer);
                    });
            }, py::arg("callback"), py::keep_alive<1, 2>())
        .def("set_callback_on_error",
            [](SimpleCommKitHttpServer& self, py::function callback) {
                auto held = holdCallback(std::move(callback));
                self.setCallback_OnError([held](ErrorCode code) {
                    py::gil_scoped_acquire gil;
                    (*held)(code);
                });
            }, py::arg("callback"), py::keep_alive<1, 2>());
}

PYBIND11_MODULE(_SimpleCommKitPyHttp, m) {
    m.doc() = "SimpleCommKit HTTP client and server Python bindings";
    m.def("get_error_description", &SimpleCommKitErrorMap::GetErrorDescription,
          py::arg("error_code"));
    m.def("get_version", &SimpleCommKit::getSimpleCommKitVersion);

    wrap_http_tls_setting(m);
    wrap_http_types(m);
    wrap_http_client(m);
    wrap_http_server(m);
}
