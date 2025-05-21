#ifndef RESPONSE_H
#define RESPONSE_H

#include "parson.h"
#include "utils.h"

typedef struct {
    int status;
    char cookie[BUFFER_SIZE];
} header_t;

typedef struct {
    header_t header;
    JSON_Value *body;
} response_t;

void free_response(response_t *response);

#endif //RESPONSE_H
