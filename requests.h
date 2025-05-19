#ifndef REQUESTS_H
#define REQUESTS_H

#include "parson.h"
#include "utils.h"

typedef struct {
    int status;
    char method[16];
    char path[64];
    char host[64];
    char content_type[64];
} header_t;

typedef struct {
    header_t header;
    JSON_Value *body;
} request_t;

typedef struct {
    int sock;
    char cookies[BUFFER_SIZE];
} context_t;

int server_connect(void);
void server_disconnect(context_t *ctx);

void free_request(request_t *request);

request_t *send_request(context_t *ctx, const char *method, const char *path, JSON_Value *body);

request_t *parse_request(context_t *ctx, const char* request);

#endif // REQUESTS_H