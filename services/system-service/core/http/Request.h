#pragma once

#ifndef REQUEST_H
#define REQUEST_H

#include<string>
#include<unordered_map>

#include "../ParseStatus.h"

namespace core::http {
    
    struct Request {
        
        std::string method;
        std::string target;
        std::string version;
        std::string body;
        
        std::unordered_map<std::string, std::string> headers;


        std::string get_content_type();
        ssize_t get_content_length();

        static ParseStatus parse(const std::string& request_string, Request& request);
    };
}

#endif
