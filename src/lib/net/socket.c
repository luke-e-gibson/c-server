#include "socket.h"
#include "../logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>

typedef struct ClientTask {
    int client_socket;
    SocketClientHandler handler;
    void* context;
} ClientTask;

static void* client_thread(void* arg) {
    ClientTask* task = (ClientTask*)arg;
    if (task == NULL) {
        return NULL;
    }

    task->handler(task->client_socket, task->context);
    close(task->client_socket);
    free(task);
    return NULL;
}

SocketServer* socket_server_create(int port, char* host) {
    SocketServer* server = malloc(sizeof(SocketServer));
    RETURN_IF_NULL(server, "Failed to allocate memory for SocketServer", NULL);

    server->socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->socket_fd == -1) {
        LOG_ERROR("Failed to create socket");
        free(server);
        return NULL;
    }

    int reuse_addr = 1;
    if (setsockopt(server->socket_fd, SOL_SOCKET, SO_REUSEADDR, &reuse_addr, sizeof(reuse_addr)) == -1) {
        LOG_ERROR("Failed to set socket options");
        close(server->socket_fd);
        free(server);
        return NULL;
    }

    memset(&server->address, 0, sizeof(server->address));
    server->address.sin_family = AF_INET;
    server->address.sin_port = htons(port);
    server->address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (host != NULL && inet_pton(AF_INET, host, &server->address.sin_addr) != 1) {
        server->address.sin_addr.s_addr = htonl(INADDR_ANY);
    }

    if(bind(server->socket_fd, (struct sockaddr*)&server->address, sizeof(server->address)) == -1) {
        LOG_ERROR("Failed to bind socket");
        close(server->socket_fd);
        free(server);
        return NULL;
    }

    if(listen(server->socket_fd, 5) == -1) {
        LOG_ERROR("Failed to listen on socket");
        close(server->socket_fd);
        free(server);
        return NULL;
    }

    return server;
}

void socket_server_listen(SocketServer* server, SocketClientHandler handle_client, void* context) {
    RETURN_VOID_IF_NULL(server, "SocketServer is NULL");
    RETURN_VOID_IF_NULL(handle_client, "Socket client handler is NULL");

    while(1) {
        int client_socket = accept(server->socket_fd, NULL, NULL);
        if (client_socket == -1) {
            LOG_ERROR("Failed to accept client connection");
            continue;
        }

        ClientTask* task = malloc(sizeof(ClientTask));
        if (task == NULL) {
            LOG_ERROR("Failed to allocate memory for client task");
            close(client_socket);
            continue;
        }
        task->client_socket = client_socket;
        task->handler = handle_client;
        task->context = context;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, client_thread, task) != 0) {
            LOG_ERROR("Failed to create thread for client");
            close(client_socket);
            free(task);
            continue;
        }
        pthread_detach(thread_id);
    }
}