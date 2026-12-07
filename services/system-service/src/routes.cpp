#include "../core/http/Router.h"
#include "../core/http/Request.h"
#include "../core/http/Response.h"

using namespace core::http;

void register_routes() {
    auto& router = Router::instance();

    router.addGet("/health", [](const Request& request, Response& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"status": "ok"})";
    });

    router.addGet("/status", [](const Request& request, Response& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"service":"system-service"})";
    });

    router.addPost("/status", [](const Request& request, Response& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"Post-body":""})" + request.body;
    });
}

