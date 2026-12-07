#include "../core/Router.h"
#include "../core/HttpRequest.h"
#include "../core/HttpResponse.h"

void register_routes() {
    auto& router = Router::instance();

    router.addGet("/health", [](const HttpRequest& request, HttpResponse& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"status": "ok"})";
    });

    router.addGet("/status", [](const HttpRequest& request, HttpResponse& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"service":"system-service"})";
    });

    router.addPost("/status", [](const HttpRequest& request, HttpResponse& response) {
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"Post-body":""})" + request.body;
    });
}

