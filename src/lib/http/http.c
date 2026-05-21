#include "http.h"
#include "../logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024

static enum HttpMethod parse_method_token(const char* method) {
    if (strcmp(method, "GET") == 0) {
        return HTTP_GET;
    }
    if (strcmp(method, "POST") == 0) {
        return HTTP_POST;
    }
    if (strcmp(method, "PUT") == 0) {
        return HTTP_PUT;
    }
    if (strcmp(method, "DELETE") == 0) {
        return HTTP_DELETE;
    }
    return HTTP_UNKNOWN;
}

static void log_route_tree(RouteTreeNode* node, int level);
static RouteTreeNode* find_route_node(RouteTreeNode* node, const char* path, enum HttpMethod method);

static RouteTreeNode* route_tree_root = NULL; // Global variable to hold the route tree root

void handle_request(int client_socket, RouteHandler* routes, int route_count) {
    if(route_tree_root == NULL) {
        route_tree_root = create_route_tree(routes, route_count);
    }

    char buffer[BUFFER_SIZE];
    int received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        close(client_socket);
        return;
    }
    buffer[received] = '\0';

    HttpRequest* request = parse_http_request(buffer);
    if (request == NULL) {
        close(client_socket);
        return;
    }

    // traverse the route tree to find the matching handler for the request path and method
    RouteTreeNode* matched_node = find_route_node(route_tree_root, request->path, request->method);

    if(matched_node != NULL && matched_node->handler != NULL) {
        RouteHandler* handler = matched_node->handler;
        HttpResponse* response = handler->handler(request);
        if (response != NULL) {
            char* http_response = build_http_response(response);
            send(client_socket, http_response, strlen(http_response), 0);
            free(http_response);
            free(response->body);
            free(response);
        } else {
            HttpResponse response = {
                .status_code = HTTP_INTERNAL_SERVER_ERROR,
                .content_type = "text/plain",
                .body = "Internal Server Error"
            };
            char* http_response = build_http_response(&response);
            send(client_socket, http_response, strlen(http_response), 0);
            free(http_response);
        }
    } else {
        HttpResponse response = {
            .status_code = HTTP_NOT_FOUND,
            .content_type = "text/plain",
            .body = "Not Found"
        };
        char* http_response = build_http_response(&response);
        send(client_socket, http_response, strlen(http_response), 0);
        free(http_response);
    }

    free(request->path);
    free(request->body);
    free(request);
    close(client_socket);
}

static RouteTreeNode* find_route_node(RouteTreeNode* node, const char* path, enum HttpMethod method) { //TODO: optimize this by breaking the path into segments and traversing the tree accordingly instead of doing a full traversal
    if (node == NULL) {
        return NULL;
    }
    if (node->handler != NULL && strcmp(node->handler->path, path) == 0 && node->handler->method == method) {
        return node;
    }
    for (int i = 0; i < node->child_count; i++) {
        RouteTreeNode* found = find_route_node(node->children[i], path, method);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

RouteTreeNode* create_route_tree(RouteHandler* routes, int route_count) {
    LOG_INFO("--- Creating route tree ---");
    LOG_INFO("Creating route tree for the first time");

    RouteTreeNode* root = malloc(sizeof(RouteTreeNode));
    if (root == NULL) {
        LOG_ERROR("Failed to allocate route tree root");
        return NULL;
    }
    root->segment = NULL;
    root->handler = NULL;
    root->children = NULL;
    root->child_count = 0;

    for (int i = 0; i < route_count; i++) {
        RouteHandler* route = &routes[i];

        if (route->path == NULL) {
            continue;
        }

        // Break the path into segments, eg: /users/get_name -> ["users", "get_name"]
        char* path_copy = strdup(route->path);
        if (path_copy == NULL) {
            continue;
        }

        RouteTreeNode* current = root;
        char* segment = strtok(path_copy, "/");
        if (segment == NULL) {
            current->handler = route;
        }

        while (segment != NULL) {
            RouteTreeNode* child = NULL;
            // Check if segment already exists in the current node's children
            for (int j = 0; j < current->child_count; j++) {
                if (strcmp(current->children[j]->segment, segment) == 0) {
                    child = current->children[j];
                    break;
                }
            }

            // If segment does not exist, create a new node
            if (child == NULL) {
                child = malloc(sizeof(RouteTreeNode));
                if (child == NULL) {
                    break;
                }
                child->segment = strdup(segment);
                child->handler = NULL;
                child->children = NULL;
                child->child_count = 0;

                current->child_count++;
                current->children = realloc(current->children, current->child_count * sizeof(RouteTreeNode*));
                current->children[current->child_count - 1] = child;
            }

            current = child;
            segment = strtok(NULL, "/");
        }

        if (current != NULL) {
            // Assign the handler to the leaf node (the last segment)
            current->handler = route;
        }
        free(path_copy);
    }
    // Log the created route tree for debugging in tree format
    log_route_tree(root, 0);
    

    LOG_INFO("--- Route tree created ---");
    return root; // Return the created route tree
}

void log_route_tree(RouteTreeNode* node, int level) {
    if (node == NULL) {
        return;
    }
    for (int i = 0; i < level; i++) {
        printf("  ");
    }
    printf("- %s", node->segment ? node->segment : "(root)");
    if (node->handler) {
        printf(" [Handler: method=%d, path=%s]", node->handler->method,
               node->handler->path ? node->handler->path : "(null)");
    }
    printf("\n");
    for (int i = 0; i < node->child_count; i++) {
        if (node->children != NULL) {
            log_route_tree(node->children[i], level + 1);
        }
    }
}

HttpRequest* parse_http_request(const char* request_str) {
    HttpRequest* request = malloc(sizeof(HttpRequest));
    if (request == NULL) {
        return NULL;
    }
    request->method = HTTP_UNKNOWN;
    request->path = NULL;
    request->body = NULL;
    
    // Parse method and path from the request string (basic parser)
    const char* method_end = strchr(request_str, ' ');
    if (method_end != NULL) {
        size_t method_len = (size_t)(method_end - request_str);
        char method_buf[8];
        if (method_len < sizeof(method_buf)) {
            memcpy(method_buf, request_str, method_len);
            method_buf[method_len] = '\0';
            request->method = parse_method_token(method_buf);
        }

        const char* path_start = method_end + 1;
        size_t path_len = strcspn(path_start, " \r\n");
        if (path_len > 0) {
            request->path = malloc(path_len + 1);
            if (request->path != NULL) {
                memcpy(request->path, path_start, path_len);
                request->path[path_len] = '\0';
            }
        }
    }

    // The rest is asumed to be the body (this is also a simplification) not safe
    char* body_start = strstr(request_str, "\r\n\r\n");
    if (body_start != NULL) {
        request->body = strdup(body_start + 4);
    } else {
        request->body = NULL;
    }
 
    return request;
}

char* build_http_response(HttpResponse* response) {
    const char* status_text;
    switch (response->status_code) {
        case HTTP_OK: status_text = "OK"; break;
        case HTTP_BAD_REQUEST: status_text = "Bad Request"; break;
        case HTTP_NOT_FOUND: status_text = "Not Found"; break;
        case HTTP_INTERNAL_SERVER_ERROR: status_text = "Internal Server Error"; break;
        default: status_text = "Unknown Status"; break;
    }

    char* http_response = malloc(BUFFER_SIZE);
    snprintf(http_response, BUFFER_SIZE, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\n\r\n%s",
             response->status_code, status_text, response->content_type, response->body);
    
    return http_response;
}