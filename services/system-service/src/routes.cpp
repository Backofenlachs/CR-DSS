#include "../core/http/Router.h"
#include "../core/http/Request.h"
#include "../core/http/Response.h"

using namespace core::http;

#include <sys/utsname.h>

void register_routes() {
    auto& router = Router::instance();

    router.addGet("/health", [](const Request& request, Response& response) {
        // Provides the system-service availability
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({"status": "ok"})";
    });

    router.addGet("/system", [](const Request& request, Response& response) {
        // Provides information about the host system.

        struct utsname system_info;

        response.content_type = "application/json";

        if (uname(&system_info) == -1) {
            response.status = 500;
            response.body = R"({"error": "Failed to retrieve system information"})";
            return;
        }

        response.status = 200;

        response.body = std::string("{") +
                "\"hostname\":\"" + system_info.nodename + "\"," +
                "\"os\":\"" + system_info.sysname + "\"," +
                "\"kernel_release\":\"" + system_info.release + "\"," +
                "\"kernel_version\":\"" + system_info.version + "\"," +
                "\"architecture\":\"" + system_info.machine + "\"" +
            "}";
    });

    router.addGet("/status", [](const Request& request, Response& response) {
        // Reports status of CR-DSS.
        // TODO: Replace hardcoded component states with actual health checks
        
        response.status = 200;
        response.content_type = "application/json";
        response.body = R"({
            "components": [
                {
                    "name": "system-service",
                    "status": "running"
                },
                {
                    "name": "risk-service",
                    "status": "running"
                },
                {
                    "name": "api",
                    "status": "running"
                }
            ]
        })";
    });
}

