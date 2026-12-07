#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string>
#include <cerrno>
#include <array>
#include <sys/time.h>
#include <exception>

#include "HttpRequest.h"
#include "HttpResponse.h"
#include "Router.h"
#include "../public/routes.h"
#include "ParseStatus.h"

/**
 * POSIX-Socket-API basics:
 * 
 * socket():   // erzeugt einen kommunikations endpunkt und gibt den file descriptor zurück.
 * bind():      // verknüpft einen socket mit einer netzwerkadress und portnummer
 * accept():    // nimmt die erste anstehende verbindungsanfrage entgegen und erstellt einen komplett neuen socket pro verbindung.
 * close():     // gibt den socket-descriptor frei und leitet das schließen der eigentlichen netzwerverbindung ein.
 *
 * g++ command:
 * g++ -Wall -Wextra -Wpedantic src/main.cpp src/HttpRequest.cpp src/HttpResponse.cpp src/Router.h src/ParseStatus.h public/routes.cpp -o system-service
*/

enum class ReadResult {
    Complete,   // Header vollständig gelesen
    InvalidData,// Nachricht Syntax falsch
    TooLarge,   // Header überschreited größenlimit
    Closed,     // Client hat die Verbindung vorzeitig geschlossen
    Timeout,    // Der Empfang hat zu lange auf weitere Daten gewartet
    Error,      // Sonstiger Socket-Fehler
};

enum class WriteResult {
    Success,    // Alle Bytes wurden erfolgreich an den Socket üergeben.
    Closed,     // Die Verbindung ist nicht mehr zum Schreiben verfügbar.
    Timeout,    // Das Schreiben konnte nicht innerhalb der vorgesehenen Zeit fortgesetzt werden.
    Error       // Ein sonstiger Socket- oder Systemfehler ist aufgetreten.
};

using Parser = std::function<ParseStatus(const std::string&)>;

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

int main() {
    /*
     * fd => File Descriptor
     *
     * socket(AF_INET, SOCK_STREAM, 0);
     * socket(Ipv4-Adressfamilie, Verbindungsorientierter Byte-Stream (hier TCP), Standardprotokoll für diese Kombination verwenden)
     *
     * socket erstellt keinen http server und auch noch keinen TCP-Listener. sondern liefert zunächst eine vom Linux-Kernel verwalteten Socket-Endpunkt erzeugten referenz zurück.
     * das ist die fileDescriptor nummer.
     * diese muss immer positiv sein.
     * 0 => standard input
     * 1 => standard output
     * 2 => standard error
     * 3 => socket => Kernel-Opjekt TCP Socket (daher wird diese descriptor number auf den meisten linux geräten 3 sein)
     * 
     * C++ besitzt dabei nicht den gesammten Socket. Es besitzt legidlich einen descriptor mit dem es den sockel ansprechen kann.
    */

    try {
        register_routes();
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize Router: " << e.what() << std::endl;
        return 1;
    }

    auto& router = Router::instance();
    std::cout << "Succesfully loaded Routes and Router \n<";
    
    int server_fd = socket(AF_INET, SOCK_STREAM, 0); // 
    if (server_fd == -1) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    std::cout << "Socket created successfully. FD: " << server_fd << '\n';
    std::cout << "PID: " << getpid() << '\n';

    // ===== bind =====
    sockaddr_in address{};

    address.sin_family = AF_INET;
    std::cout << "sin_family: " << address.sin_family << std::endl;
    address.sin_port = htons(8081);
    std::cout << "sin_port " << ntohs(address.sin_port) << std::endl;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // INADDR_ANY entspricht 0.0.0.0 
    std::cout << "s_addr " << ntohl(address.sin_addr.s_addr) << std::endl;

    // Bind socket to address
    if (bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1) {
        std::perror("bind");
        close(server_fd);
        return 1;
    }

    std::cout << "Socket bound to 127.0.0.1:8081" << std::endl;
    
    // ===== listen =====
    if (listen(server_fd, 5) == -1 ) {
        std::perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "Listening... \n";
    

    // ===== accept =====
    bool running = true;
    while(running){
        sockaddr_in client_address{};
        socklen_t client_address_len = sizeof(client_address);

        // accept incoming connection
        int client_fd = accept(
            server_fd,
            reinterpret_cast<sockaddr*>(&client_address),
            &client_address_len
        );

        if (client_fd == -1) {
            std::perror("accept");
            break;
        }

        // Convert client IP to readable text
        char client_ip[INET_ADDRSTRLEN] {};

        if (inet_ntop(
            AF_INET,
            &client_address.sin_addr,
            client_ip,
            sizeof(client_ip)
            ) == nullptr) {
            std::perror("net_ntop of client_ip");
            close(client_fd);
            close(server_fd);
            return 1;
        }

        std::cout <<"Client connected !" << std::endl;
        std::cout << "CLIENT FD: " << client_fd << std::endl;
        std::cout << "Client IP: " << client_ip << std::endl;
        std::cout << "Client Port: " << ntohs(client_address.sin_port) << std::endl;

        timeval timeout{};
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        if (setsockopt(
                client_fd,
                SOL_SOCKET,
                SO_RCVTIMEO,
                &timeout,
                sizeof(timeout)
            ) == -1) {
            std::perror("setsockopt");
            close(client_fd);
            continue;
        }

        // ===== reading =====
        std::string request_data;
        HttpRequest request;

        ReadResult result = read_data(
            client_fd,
            request_data,
            [&request](const std::string& data) {           // die Signatur des alias "Parser" funktioniert und wir können gleichzeitig das resquest object manipulieren.
                return HttpRequest::parse(data, request); 
            }
        );

        if (result != ReadResult::Complete) {
            switch (result) {
                case ReadResult::TooLarge:
                    std::cerr << "Received Data outrun the maximum Byte Limit" << std::endl;
                    break;
                
                case ReadResult::Closed:
                    std::cerr << "Client closed connection" << std::endl;
                    break;
                
                case ReadResult::Timeout:
                    std::cerr << "Request timeout" << std::endl;
                    break;

                default:
                    std::perror("recv");
                    break;
            }

            close(client_fd);
            continue;
        }


        std::cout << "=== REQUEST START (" << request_data.size() << " Bytes) ===\n";
        std::cout << request.method << " " << request.target << " " << request.version << std::endl;
        for (const auto& [k, v] : request.headers) {
            std::cout << k << " => " << v << "\n";
        }
        std::cout << "=== REQUEST END ===" << std::endl;

        // TODO: Implement Router.dispatch here
        HttpResponse response{};
        Router::DispatchResult dispatch_result = router.dispatch(request, response);

        if (dispatch_result != Router::DispatchResult::Success) {
            std::cout << "[Router]: Something went Wrong" << std::endl;
        } else if (dispatch_result == Router::DispatchResult::HandlerError) {
            std::cout << "[Router]: a Response is not possible - closing client connection" << std::endl;
            close(client_fd);
            continue;
        }

        // ===== sending =====
        WriteResult write_result = write_data(client_fd, response.serialize());

        switch (write_result) {
            case WriteResult::Success:
                break;
            
            case WriteResult::Closed:
                std::cerr << "Connection closed during response\n";
                break;

            case WriteResult::Timeout:
                std::cerr << "Response timed out\n";
                break;

            case WriteResult::Error:
                std::cout << "Failed to write response\n";
                break;
        }

        close(client_fd);
    }
    // Close connection
    close(server_fd);

    return 0;
}