#include "SocketIO.h"

#include <sys/socket.h>
#include <cerrno>
#include <array>
#include <iostream>

namespace core::network {
    
    ReadResult read_data(int client_fd, std::string& data, const Parser& parser) {

        constexpr size_t MAX_DATA_SIZE = 8192;   // 8 KiB

        std::array<char, 1024> buffer{};

        data.clear();

        while (true) {
            ssize_t bytes_recieved = recv(
                client_fd,
                buffer.data(),
                buffer.size(),
                0
            );

            if (bytes_recieved == -1) {
                if (errno == EINTR) {
                    continue;
                }

                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    return ReadResult::Timeout;
                }

                return ReadResult::Error;
            }

            if (bytes_recieved == 0) {
                return ReadResult::Closed;
            }

            if (static_cast<size_t>(bytes_recieved) > MAX_DATA_SIZE - data.size()) {
                return ReadResult::TooLarge;
            }


            data.append(
                buffer.data(),
                static_cast<size_t>(bytes_recieved)
            );

            switch (parser(data)) {
                case ParseStatus::Success:
                    return ReadResult::Complete;
                
                case ParseStatus::Invalid:
                    return ReadResult::InvalidData;
                
                case ParseStatus::Incomplete:
                    continue;   // noch nicht alle Daten empfangen => weitere daten aus dem Socket-Empfangsbuffer holen
            }
        }
    }

    WriteResult write_data(int client_fd, const std::string& data) {

        size_t total_sent = 0;

        while (total_sent < data.size()) {

            const ssize_t bytes_sent = send(
                client_fd,
                data.data() + total_sent,
                data.size() - total_sent,
                MSG_NOSIGNAL
            );

            if (bytes_sent == -1) {

                // socket errors
                // https://man7.org/linux/man-pages/man2/send.2.html#ERRORS

                switch (errno) {
                    case EINTR:
                        continue;

                    case EPIPE:
                    case ECONNRESET:
                    case ENOTCONN:
                        return WriteResult::Closed;

                    case EAGAIN:
                    case ETIMEDOUT:
                        return WriteResult::Timeout;

                    default:
                        return WriteResult::Error;
                }
            }

            if (bytes_sent == 0) {
                std::cerr << "No bytes sent\n";
                return WriteResult::Error;
            }

            total_sent += static_cast<size_t>(bytes_sent);
        }

        std::cout << "Sent " << total_sent << " bytes\n";

        return WriteResult::Success;
    }
}