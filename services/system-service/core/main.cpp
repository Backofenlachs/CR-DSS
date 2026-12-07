#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string>

#include <sys/time.h>
#include <exception>

#include "http/Request.h"
#include "http/Response.h"
#include "http/Router.h"
#include "../src/routes.h"
#include "network/SocketIO.h"

/**
 * POSIX-Socket-API basics:
 * 
 * socket():   // erzeugt einen kommunikations endpunkt und gibt den file descriptor zurück.
 * bind():      // verknüpft einen socket mit einer netzwerkadress und portnummer
 * accept():    // nimmt die erste anstehende verbindungsanfrage entgegen und erstellt einen komplett neuen socket pro verbindung.
 * close():     // gibt den socket-descriptor frei und leitet das schließen der eigentlichen netzwerverbindung ein.
 *
 * g++ command:
 * g++ -Wall -Wextra -Wpedantic core/main.cpp core/network/SocketIO.cpp core/Request.cpp core/http/Response.cpp core/Router.h core/ParseStatus.h src/routes.cpp -o system-service
*/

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

    auto& router = core::http::Router::instance();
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
        core::http::Request request;

        core::network::ReadResult result = core::network::read_data(
            client_fd,
            request_data,
            [&request](const std::string& data) {           // die Signatur des alias "Parser" funktioniert und wir können gleichzeitig das resquest object manipulieren.
                return core::http::Request::parse(data, request); 
            }
        );

        if (result != core::network::ReadResult::Complete) {
            switch (result) {
                case core::network::ReadResult::TooLarge:
                    std::cerr << "Received Data outrun the maximum Byte Limit" << std::endl;
                    break;
                
                case core::network::ReadResult::Closed:
                    std::cerr << "Client closed connection" << std::endl;
                    break;
                
                case core::network::ReadResult::Timeout:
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
        core::http::Response response{};
        core::http::Router::DispatchResult dispatch_result = router.dispatch(request, response);

        if (dispatch_result !=  core::http::Router::DispatchResult::Success) {
            std::cout << "[Router]: Something went Wrong" << std::endl;
        } else if (dispatch_result ==  core::http::Router::DispatchResult::HandlerError) {
            std::cout << "[Router]: a Response is not possible - closing client connection" << std::endl;
            close(client_fd);
            continue;
        }

        // ===== sending =====
        core::network::WriteResult write_result = core::network::write_data(client_fd, response.serialize());

        switch (write_result) {
            case core::network::WriteResult::Success:
                break;
            
            case core::network::WriteResult::Closed:
                std::cerr << "Connection closed during response\n";
                break;

            case core::network::WriteResult::Timeout:
                std::cerr << "Response timed out\n";
                break;

            case core::network::WriteResult::Error:
                std::cout << "Failed to write response\n";
                break;
        }

        close(client_fd);
    }
    // Close connection
    close(server_fd);

    return 0;
}