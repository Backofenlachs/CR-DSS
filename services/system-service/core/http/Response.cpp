#include "Response.h"
#include <array>

namespace core::http {

    std::string Response::serialize() const {

        // TODO: Validate HTTP response fields before serialization.
        // TODO: Resolve status reason phrase based on HTTP status code.

        std::string status_line = version + " " + std::to_string(this->status) + " OK\r\n";

        std::array<std::string, 3> header_fields = {
            "Content-Type: " + this->content_type,
            "Content-Length: " + std::to_string(this->body.size()),
            "Connection: close"
        };

        std::string res = status_line;

        for (const auto& field : header_fields) {
            res += field + "\r\n";
        }

        res += "\r\n";
        res += this->body;

        return res;
    }
}