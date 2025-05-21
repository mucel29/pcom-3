#include "request.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "utils.h"
#include "parson.h"

int server_connect(void) {
    int rc = 0;

    // Create TCP socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    DIE(sock < 0, "Failed to create socket.");

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    inet_pton(AF_INET, SERVER_ADDR, &server_addr.sin_addr.s_addr);
    server_addr.sin_port = htons(SERVER_PORT);

    rc = connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    DIE(rc < 0, "Failed to connect to server.");

    return sock;
}

void server_disconnect(const int sock) {
    close(sock);
}

ssize_t send_tcp(const int sock, const char *buffer, size_t size) {
    const char *p = buffer;
    ssize_t sent_bytes = 0;

    do {
        sent_bytes = send(sock, p, size, 0);
        if (sent_bytes < 0) {
            return sent_bytes;
        }

        p += sent_bytes;
        size -= sent_bytes;
    } while (sent_bytes > 0 && size > 0);

    return p - buffer;
}


ssize_t recv_tcp(const int sock, char *buffer, size_t size) {
    if (buffer == NULL) {
        return -1;
    }

    char *p = buffer;
    ssize_t recv_bytes = 0;

    do {
        recv_bytes = recv(sock, p, size, 0);
        if (recv_bytes < 0) {
            return recv_bytes;
        }

        p += recv_bytes;
        size -= recv_bytes;
    } while (recv_bytes > 0 && size > 0);

    return p - buffer;
}

response_t *parse_response(context_t *ctx, const char* src) {
    int rc = 0;

    response_t *response = calloc(1, sizeof(response_t));

    char line[256] = {0};
    const char *p = src;

    // Get the status code
    char *line_end = strstr(p, "\r\n");
    DIE(line_end == NULL, "Malformed response: no status line found.");

    strncpy(line, p, line_end - p);
    rc = sscanf(line, "HTTP/1.1 %d", &response->header.status);
    DIE(rc < 0, "Failed to parse status code.");

    // Go to the next line
    p = line_end + 2;

    // Extract cookies
    char *cookie_pointer = strstr(p, "Set-Cookie: ");
    if (cookie_pointer != NULL) {
        line_end = strstr(cookie_pointer, "\r\n");

        char cookie[BUFFER_SIZE] = {0};
        strncpy(cookie, cookie_pointer, line_end - cookie_pointer);

        sscanf(cookie, "Set-Cookie: %s", response->header.cookie);
    }



    // Parse body
    char *header_end = strstr(p, "\r\n\r\n");
    DIE(header_end == NULL, "Malformed response: no body found.");

    header_end += 4;
    response->body = json_parse_string(header_end);
    DIE(response->body == NULL, "Malformed response: Couldn't parse body: %s", header_end);

    return response;
}

response_t *send_request(context_t *ctx, const request_t *req) {
    int rc = 0;

    int sock = server_connect();

    char *body_serialized;
    if (req->body != NULL) {
        body_serialized = json_serialize_to_string(req->body);
    } else {
        body_serialized = calloc(1, sizeof(char));
    }

    char host[32];
    sprintf(host, "%s:%d", SERVER_ADDR, SERVER_PORT);

    char cookie_header[BUFFER_SIZE] = {0};
    if (ctx->cookie != NULL && strlen(ctx->cookie) > 0) {
        sprintf(cookie_header, "Cookie: %s\r\n", ctx->cookie);
    }

    char auth_header[BUFFER_SIZE + 32] = {0};
    if (req->auth) {
        sprintf(auth_header, "Authorization: Bearer %s\r\n", ctx->jwt);
    }

    char request[3 * BUFFER_SIZE] = {0};
    sprintf(request,
    "%s %s HTTP/1.1\r\n"
    "Host: %s\r\n"
    "Connection: close\r\n"
    "%s"
    "%s"
    "Content-Type: application/json\r\n"
    "Content-Length: %zu\r\n"
    "\r\n"
    "%s", req->method, req->path, host, cookie_header, auth_header, strlen(body_serialized), body_serialized);

    // Equivalent to free, no problem if body was NULL
    json_free_serialized_string(body_serialized);

    rc = send_tcp(sock, request, strlen(request));
    DIE(rc < 0, "Failed to send request.");

    // Clear request to be reused
    memset(request, 0, BUFFER_SIZE);

    rc = recv_tcp(sock, request, BUFFER_SIZE);
    DIE(rc < 0, "Failed to receive response.");

    server_disconnect(sock);

    return parse_response(ctx, request);
}

bool send_api(context_t *ctx, user_type_t user_type, const request_t *req, response_t **res) {
    // Decide which cookie to use
    switch (user_type) {
        case USER:
            ctx->cookie = ctx->user_cookie;
            break;
        case ADMIN:
            ctx->cookie = ctx->admin_cookie;
            break;
        default:
            ctx->cookie = NULL;
    }

    response_t *temp_res = send_request(ctx, req);
    bool success = temp_res->header.status >= 200 && temp_res->header.status < 300;

    // Free body
    if (req->body != NULL) {
        json_value_free(req->body);
    }


    if (req->handle) {
        if (success) {
            const char *success_message = json_object_get_string(json_value_get_object(temp_res->body), "message");

            // Try to print a success message if a message is available or a fallback exists
            if (success_message != NULL || req->success_fallback != NULL) {
                printf("SUCCESS: [%d] %s\n",
                       temp_res->header.status,
                       success_message != NULL
                           ? success_message
                           : req->success_fallback);

            }
        } else {
            const char *error_message = json_object_get_string(json_value_get_object(temp_res->body), "error");

            // Try to print a error message if a message is available or a fallback exists
            if (error_message != NULL || req->error_fallback != NULL) {
                printf("ERROR: [%d] %s\n",
                       temp_res->header.status,
                       error_message != NULL
                           ? error_message
                           : req->error_fallback);
            }
        }
    }

    // Pass the response only on success and if the pointer is valid
    if (res != NULL && success) {
        *res = temp_res;
    } else {
        free_response(temp_res);
    }

    return success;
}
