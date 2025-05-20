#include "requests.h"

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

void server_disconnect(context_t *ctx) {
    close(ctx->sock);
}


void free_request(request_t *request) {
    json_value_free(request->body);
    free(request);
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

request_t *send_request(context_t *ctx, const char *method, const char *path, bool auth, JSON_Value *body) {
    int rc = 0;

    ctx->sock = server_connect();

    char *body_serialized;
    if (body != NULL) {
        body_serialized = json_serialize_to_string(body);
    } else {
        body_serialized = calloc(1, sizeof(char));
    }

    char host[32];
    sprintf(host, "%s:%d", SERVER_ADDR, SERVER_PORT);

    char cookie_header[BUFFER_SIZE] = {0};
    if (ctx->cookie != NULL && strlen(ctx->cookie) > 0) {
        sprintf(cookie_header, "Cookie: %s\r\n", ctx->cookie);
    }

    char auth_header[BUFFER_SIZE] = {0};
    if (auth) {
        sprintf(auth_header, "Authorization: Bearer %s\r\n", ctx->jwt);
    }

    char request[BUFFER_SIZE] = {0};
    sprintf(request,
    "%s %s HTTP/1.1\r\n"
    "Host: %s\r\n"
    "Connection: close\r\n"
    "%s"
    "%s"
    "Content-Type: application/json\r\n"
    "Content-Length: %zu\r\n"
    "\r\n"
    "%s", method, path, host, cookie_header, auth_header, strlen(body_serialized), body_serialized);

//    LOG("request: %s", request);

    // Equivalent to free, no problem if body was NULL
    json_free_serialized_string(body_serialized);

    rc = send_tcp(ctx->sock, request, strlen(request));
    DIE(rc < 0, "Failed to send request.");

    // Clear request to be reused
    memset(request, 0, BUFFER_SIZE);

    rc = recv_tcp(ctx->sock, request, BUFFER_SIZE);
    DIE(rc < 0, "Failed to receive request.");

//    LOG("response: \n%s", request);

    server_disconnect(ctx);

    return parse_request(ctx, request);
}

request_t *parse_request(context_t *ctx, const char* request) {
    int rc = 0;

    request_t *response = calloc(1, sizeof(request_t));

    char line[256] = {0};
    const char *p = request;

    // Get the status code
    char *line_end = strstr(p, "\r\n");
    DIE(line_end == NULL, "Malformed response: no status line found.");

    strncpy(line, p, line_end - p);
    rc = sscanf(line, "HTTP/1.1 %d", &response->header.status);
    DIE(rc < 0, "Failed to parse status code.");

//    LOG("response: %s", request);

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