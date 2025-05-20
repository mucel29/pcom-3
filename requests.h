#ifndef REQUESTS_H
#define REQUESTS_H

#include <stdbool.h>

#include "parson.h"
#include "utils.h"

typedef struct {
    int status;
    char cookie[BUFFER_SIZE];
} header_t;

typedef struct {
    header_t header;
    JSON_Value *body;
} request_t;

typedef struct {
    int sock;
    char admin_cookie[BUFFER_SIZE];
    char user_cookie[BUFFER_SIZE];
    char *cookie;
    char jwt[BUFFER_SIZE];
} context_t;

int server_connect(void);
void server_disconnect(context_t *ctx);

void free_request(request_t *request);

request_t *send_request(context_t *ctx, const char *method, const char *path, bool auth, JSON_Value *body);

request_t *parse_request(context_t *ctx, const char* request);

#endif // REQUESTS_H