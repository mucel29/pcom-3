#include "response.h"

#include <stdlib.h>

void free_response(response_t *response) {
    json_value_free(response->body);
    free(response);
}
