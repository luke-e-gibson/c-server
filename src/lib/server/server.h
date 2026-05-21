#pragma once
#include "../http/http.h"
#include "../net/socket.h"

typedef struct Server {
    char* host;
    int port;
    
    SocketServer* socket_server; // Socket server for handling incoming connections

    RouteHandler* routes; // Array of RouteHandler
    int route_count; // Number of routes
} Server;

Server* create_server(char* host, int port);
void add_route(Server* server, enum HttpMethod method, char* path, RouteHandlerFunction handler);
int start_server(Server* server);