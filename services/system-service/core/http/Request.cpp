#include "Request.h"

#include<iostream>
#include<sstream>
#include<vector>

namespace core::http {
    std::string Request::get_content_type() {
        auto it = this->headers.find("content-type");

        if (it == this->headers.end()) {
            return "application/octet-stream";
        }

        return it->second;
    }

    ssize_t Request::get_content_length() {
        auto it = this->headers.find("content-length");

        if (it == this->headers.end()) {
            return 0;
        }

        const std::string& value = it->second;

        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) {
            return -1;
        }

        try {
            return std::stoi(value);
        } catch (const std::invalid_argument&) {
            return -1;
        } catch (const std::out_of_range&) {
            return -1;
        }
    }

    ParseStatus Request::parse(const std::string& request_string, Request& request) {
        Request parsed_request;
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

                        // normalize headers to lowercase
                        for (char& c : key) {
                            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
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

        ssize_t parsed_content_length = parsed_request.get_content_length();

        if (parsed_content_length < 0) {
            return ParseStatus::Invalid;
        }

        if (parsed_content_length > 0) {

            if (request_string.size() - body_start < static_cast<size_t>(parsed_content_length)) {
                // validate - not complete body request recieved
                return ParseStatus::Incomplete;
            }

            parsed_request.body = request_string.substr(
                body_start,
                parsed_content_length
            );  
        }

        // return sucess with no or complete content body
        request = std::move(parsed_request);

        return ParseStatus::Success;
    }
}
