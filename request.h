#ifndef REQUEST_H
#define REQUEST_H

#include <stdbool.h>

#include "utils.h"
#include "response.h"
#include "parson.h"

typedef struct {
    char admin_cookie[BUFFER_SIZE];
    char user_cookie[BUFFER_SIZE];
    char *cookie;
    char jwt[BUFFER_SIZE];
} context_t;

typedef struct {
    const char *method;
    const char *path;
    bool auth;
    JSON_Value *body;

    bool handle;
    const char *success_fallback;
    const char *error_fallback;
} request_t;

response_t *send_request(context_t *ctx, const request_t *req);

typedef enum {
    ADMIN,
    USER,
    NONE
} user_type_t;

bool send_api(context_t *ctx, user_type_t user_type, const request_t *req, response_t **res);

#endif // REQUEST_H