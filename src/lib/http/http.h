#pragma once

enum HttpStatusCode {
    HTTP_OK = 200,
    HTTP_BAD_REQUEST = 400,
    HTTP_NOT_FOUND = 404,
    HTTP_INTERNAL_SERVER_ERROR = 500
};

enum HttpMethod {
    HTTP_GET,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_UNKNOWN
};

typedef void* (*RouteHandlerFunction)(void*);

typedef struct RouteHandler {
    enum HttpMethod method;
    char* path;
    RouteHandlerFunction handler; // Function pointer to the handler function that takes a void pointer as an argument and returns a void pointer
} RouteHandler;

typedef struct HttpResponse {
    enum HttpStatusCode status_code;
    char* content_type;
    char* body;
} HttpResponse;

typedef struct HttpRequest {
    enum HttpMethod method;
    char* path;
    char* body;
} HttpRequest;

typedef struct RouteTreeNode {
    char* segment; // Path segment for this node
    RouteHandler* handler; // Handler for this node (if it's a leaf)
    struct RouteTreeNode** children; // Children nodes
    int child_count; // Number of children
} RouteTreeNode;

RouteTreeNode* create_route_tree(RouteHandler* routes, int route_count);
HttpRequest* parse_http_request(const char* request_str);
char* build_http_response(HttpResponse* response);
void handle_request(int client_socket, RouteHandler* routes, int route_count);

