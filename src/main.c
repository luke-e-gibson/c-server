#include "lib/logger.h"
#include "lib/http/http.h"
#include "lib/server/server.h"
#include <stdlib.h>
#include <string.h>

int counter = 0;

static void* hello_handler(void* request) {
    (void)request;

    HttpResponse* response = malloc(sizeof(HttpResponse));
    if (response == NULL) {
        return NULL;
    }

    response->status_code = HTTP_OK;
    response->content_type = "text/plain";
    response->body = malloc(100 * sizeof(char)); // Allocate enough space for the formatted string
    if (response->body == NULL) {
        free(response);
        return NULL;
    }
    snprintf(response->body, 100, "Hello, World! Counter: %d", counter);
    counter++;
    return response;
}

int main() {
    Server* server = create_server("localhost", 8080);
    RETURN_IF_NULL(server, "Failed to create server", 1);

    LOG_INFO("Server created at localhost:8080");

    add_route(server, HTTP_GET, "/hello", hello_handler);
    add_route(server, HTTP_GET, "/hello/world", hello_handler);

    add_route(server, HTTP_GET, "/book", hello_handler);
    add_route(server, HTTP_POST, "/book/add", hello_handler);
    add_route(server, HTTP_DELETE, "/book/delete", hello_handler);
    add_route(server, HTTP_PUT, "/book/update", hello_handler);

    int result = start_server(server);
    if (result != 0) {
        LOG_ERROR("Failed to start server");
        return 1;
    }

    return 0;
}