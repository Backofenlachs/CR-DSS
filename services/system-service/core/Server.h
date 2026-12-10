#pragma once

#ifndef SERVER_H
#define SERVER_H

#include "http/Router.h"

namespace core {
    class Server {
    
    private:
        http::Router& router;

    public:
        Server(http::Router& router);

        int run();
    };
}

#endif