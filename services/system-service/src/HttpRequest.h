#pragma once

#ifndef HTTPREQUEST_H
#define HTTPREQUEST_H

#include<string>
#include<unordered_map>

#include "ParseStatus.h"

struct HttpRequest {
    
    std::string method;
    std::string target;
    std::string version;
    std::string body;
    
    std::unordered_map<std::string, std::string> headers;


    std::string get_content_type();
    ssize_t get_content_length();

    static ParseStatus parse(const std::string& request_string, HttpRequest& request);
};

#endif
