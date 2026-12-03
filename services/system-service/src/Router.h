#pragma once

#ifndef ROUTER_H
#define ROUTER_H

#include <functional>
#include <unordered_map>

#include "HttpRequest.h"
#include "HttpResponse.h"


class Router {
private:
    using Handler = std::function<void(const HttpRequest&, HttpResponse&)>;

    // routes regestry: Method => path => handler
    std::unordered_map<std::string, std::unordered_map<std::string, Handler>> routes;

    Router() = default;
public:
    static Router& instance() {
        // Meyers' Singelton pattern
        // https://laristra.github.io/flecsi/src/developer-guide/patterns/meyers_singleton.html
        static Router router;
        return router;
    }

    Router(const Router&) = delete;
    Router& operator=(const Router&) = delete;

    void addGet(const std::string& path, Handler h) {
        this->routes["GET"][path] = h; 
    }

    void addPost(const std::string& path, Handler h) {
        this->routes["POST"][path] = h;
    }

    enum class DispatchResult {
        Success,            // Handler lief erfolgreich, Response gesetzt
        HandlerError,       // Exception im Handler / liefert ungültiges Response object
        MethodNotAllowed,   // Methode nicht registiert
        NotFound            // Path nicht gefunden -> 404
    };

    DispatchResult dispatch(HttpRequest& request, HttpResponse& response) {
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
    };

};

#endif