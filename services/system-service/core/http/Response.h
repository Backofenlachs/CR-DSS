#pragma once

#ifndef RESPONSE_H
#define RESPONSE_H

#include<string>

namespace core::http {
    
    struct Response {

        std::string version = "HTTP/1.1";
        int status;
        std::string content_type = "application/json";
        std::string body;

        // erstmal noch keine status zurückgeben. weil es ein internes objekt ist. das sollte im optimalfall richtig sein.
        std::string serialize() const; // darf die member lesen, aber nicht verändern
    };

}

#endif