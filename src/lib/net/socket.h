#pragma once
#include <arpa/inet.h>

typedef struct SocketServer {
    int socket_fd;
    struct sockaddr_in address;
} SocketServer;

typedef void (*SocketClientHandler)(int client_socket, void* context);

void socket_server_listen(SocketServer* server, SocketClientHandler handle_client, void* context);
SocketServer* socket_server_create(int port, char* host);