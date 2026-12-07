
#include "core/http/Router.h"
#include "core/Server.h"
#include "src/routes.h"

#include <iostream>


int main() {
    auto& router = core::http::Router::instance();

    try {
        register_routes();
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize Router: " << e.what() << std::endl;
        return 1;
    }


    core::Server server(router);

    server.run();

    return 0;
}