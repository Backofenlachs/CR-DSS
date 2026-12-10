#pragma once

#ifndef ROUTER_H
#define ROUTER_H

#include <functional>
#include <unordered_map>
#include <string>

#include "Request.h"
#include "Response.h"

namespace core::http {
   
    class Router {
        private:
            using Handler = std::function<void(const Request&, Response&)>;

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

            void addGet(const std::string& path, Handler h);

            void addPost(const std::string& path, Handler h);

            enum class DispatchResult {
                Success,            // Handler lief erfolgreich, Response gesetzt
                HandlerError,       // Exception im Handler / liefert ungültiges Response object
                MethodNotAllowed,   // Methode nicht registiert
                NotFound            // Path nicht gefunden -> 404
            };

            DispatchResult dispatch(Request& request, Response& response);

    };

} 
#endif