#include "HttpRequest.h"

#include<iostream>
#include<sstream>
#include<vector>


ParseStatus HttpRequest::parse(const std::string& request_string, HttpRequest& request) {
    HttpRequest parsed_request;
    std::unordered_map<std::string, std::string> parsed_headers;


    // Check whether http message head is complete
    size_t header_end = request_string.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        return ParseStatus::Incomplete; // Vorerst einfach beenden wenn kein vollständiger header existiert
    }

    size_t start = 0;
    size_t end = request_string.find("\r\n");


    size_t i = 0;
    size_t request_line_parts = 0;
    
    while (end != std::string::npos && end <= header_end) { // reading header

        std::string line = request_string.substr(start, end - start);

        size_t line_start = 0;
        size_t j = 0;
        std::string key = "";

        while (true) {              // Line Loop
            size_t space_pos = line.find(' ', line_start);
            
            std::string word = line.substr(line_start, 
                space_pos == std::string::npos 
                    ? std::string::npos 
                    : space_pos - line_start
            );

            // First line: METHOD TARGET VERSION  
            if (i == 0) {
                if (j == 0) {
                    parsed_request.method = word;
                } else if (j == 1) {
                    parsed_request.target = word;
                } else if (j == 2) {
                    parsed_request.version = word;
                }

                request_line_parts++;
            } else { // Remaining lines: HTTP headers
                if (j == 0) {
                    key = word;

                    // Remove trailing colon
                    if (!key.empty() && key.back() == ':') {
                        key.pop_back();
                    }

                    parsed_headers[key] = "";
                } else {
                    if (!parsed_headers[key].empty()) {
                        parsed_headers[key] += " ";
                    }

                    parsed_headers[key] += word;
                }
            }

            if (space_pos == std::string::npos) {
            break;
            }

            line_start = space_pos + 1;
            j++;
        }


        i++;
        start = end + 2;
        end = request_string.find("\r\n", start);
    }

    parsed_request.headers = move(parsed_headers);
   

    // Validate request line
    if (request_line_parts != 3 || 
        parsed_request.method.empty() ||
        parsed_request.target.empty() || 
        parsed_request.version.empty()) {
        
        return ParseStatus::Invalid;
    }

    // reading body
    size_t body_start = header_end + 4;

    auto it = parsed_request.headers.find("Content-Length");

    if (it != parsed_request.headers.end()) {
        
        std::cout << "-- found content length\n";

        // Parse and validate content-length
        const std::string& value = it->second;

        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) {
            return ParseStatus::Invalid;
        }

        int parsed_content_length;

        try {
            parsed_content_length = std::stoi(value);
        } catch (const std::invalid_argument&) {
            return ParseStatus::Invalid;
        } catch (const std::out_of_range&) {
            return ParseStatus::Invalid;
        }

        std::cout << "-- sucessfully converted " << std::endl;

        if (parsed_content_length < 0) {
            return ParseStatus::Invalid;
        }
        
        if (parsed_content_length == 0) {
            request = std::move(parsed_request);
            return ParseStatus::Success;
        }

        std::cout << "-- bpoint 0" << std::endl;
        std::cout << "-- request-size: " << request_string.size() << std::endl; 
        std::cout << "-- body size: " << request_string.size() - body_start << std::endl; 
        std::cout << "-- parsed_content_length: " << parsed_content_length << std::endl;



        if (request_string.size() - body_start < static_cast<size_t>(parsed_content_length)) {
            // validate - complete body request recieved
            return ParseStatus::Incomplete;
        }

        std::cout << "-- bpoint 1" << std::endl;

        parsed_request.body = request_string.substr(
            body_start,
            parsed_content_length
        );  
    }
    
    std::cout << "body" << parsed_request.body << std::endl ;

    request = std::move(parsed_request);

    return ParseStatus::Success;
}