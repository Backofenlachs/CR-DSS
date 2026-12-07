#include "Server.h"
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
 * g++ -Wall -Wextra -Wpedantic core/Server.cpp core/network/SocketIO.cpp core/http/Request.cpp core/http/Response.cpp core/http/Router.cpp core/ParseStatus.h main.cpp src/routes.cpp -o system-service
*/

namespace core {

    Server::Server(http::Router& router) : router(router) {}

    int Server::run() {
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
            http::Request request;

            network::ReadResult result = network::read_data(
                client_fd,
                request_data,
                [&request](const std::string& data) {           // lambda function als adapter/wrapper
                    return http::Request::parse(data, request); 
                }
            );

            if (result != network::ReadResult::Complete) {
                switch (result) {
                    case network::ReadResult::TooLarge:
                        std::cerr << "Received Data outrun the maximum Byte Limit" << std::endl;
                        break;
                    
                    case network::ReadResult::Closed:
                        std::cerr << "Client closed connection" << std::endl;
                        break;
                    
                    case network::ReadResult::Timeout:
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
            http::Response response{};
            http::Router::DispatchResult dispatch_result = router.dispatch(request, response);
            
            switch (dispatch_result) {

                case http::Router::DispatchResult::Success:
                    break;

                case http::Router::DispatchResult::NotFound:
                    std::cerr << "[Router]: Route not found\n";
                    break;

                case http::Router::DispatchResult::MethodNotAllowed:
                    std::cerr << "[Router]: Method not allowed\n";
                    break;

                case http::Router::DispatchResult::HandlerError:
                    std::cerr << "[Router]: Handler failed\n";
                    close(client_fd);
                    continue;
            }

            // ===== sending =====
            network::WriteResult write_result = network::write_data(client_fd, response.serialize());

            switch (write_result) {
                case network::WriteResult::Success:
                    break;
                
                case network::WriteResult::Closed:
                    std::cerr << "Connection closed during response\n";
                    break;

                case network::WriteResult::Timeout:
                    std::cerr << "Response timed out\n";
                    break;

                case network::WriteResult::Error:
                    std::cout << "Failed to write response\n";
                    break;
            }

            close(client_fd);
        }
        // Close connection
        close(server_fd);

        return 0;
    }
}