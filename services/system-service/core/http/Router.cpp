#include "Router.h"


namespace core::http {

    Router::DispatchResult Router::dispatch(Request& request, Response& response) {
        auto method_it = routes.find(request.method);
        if (method_it == routes.end()) {
            response.status = 405;
            response.body = "METHOD_NOT_ALLOWED";
            return DispatchResult::MethodNotAllowed;
        }

        auto path_it = method_it->second.find(request.target);
        if (path_it == method_it->second.end()) {
            response.status = 404;
            response.body = "NOT_FOUND";
            return DispatchResult::NotFound;
        }

        try {
            path_it->second(request, response);
            return DispatchResult::Success;
        } catch (const std::exception& e) {
            return DispatchResult::HandlerError;
        }
    }

    void Router::addGet(const std::string& path, Handler h) {
        this->routes["GET"][path] = h; 
    }

    void Router::addPost(const std::string& path, Handler h) {
        this->routes["POST"][path] = h;
    }
}
