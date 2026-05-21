#include "server.h"
#include "../logger.h" 
#include "../http/http.h" 
#include <stdlib.h>

Server* create_server(char* host, int port) {
    Server* server = (Server*)malloc(sizeof(Server));
    if (server == NULL) {
        return NULL;
    }
    
    server->host = host;
    server->port = port;

    server->socket_server = socket_server_create(port, host);
    if (server->socket_server == NULL) {
        free(server);
        return NULL;
    }

    server->routes = NULL;
    server->route_count = 0;
    
    return server;
}

void add_route(Server* server, enum HttpMethod method, char* path, void* (*handler)(void*)) {
    server->route_count++;
    server->routes = (RouteHandler*)realloc(server->routes, server->route_count * sizeof(RouteHandler));
    
    RouteHandler* new_route = &server->routes[server->route_count - 1];
    new_route->method = method;
    new_route->path = path;
    new_route->handler = handler;
}

static void handle_client(int client_socket, void* context) {
    Server* server = (Server*)context;
    if (server == NULL) {
        return;
    }

    handle_request(client_socket, server->routes, server->route_count);
}

int start_server(Server* server) {
    if (server == NULL || server->socket_server == NULL) {
        return -1;
    }

    socket_server_listen(server->socket_server, handle_client, server);
    return 0;
}