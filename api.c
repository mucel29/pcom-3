#include "api.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

const d_table_entry_t *find_entry(const d_table_t *table, const char *cmd) {
    for (int i = 0; i < table->size; i++) {
        if (strcmp(table->entries[i].cmd, cmd) == 0) {
            return table->entries + i;
        }
    }
    return NULL;
}

typedef enum {
    STRING,
    NUMBER
} field_type_t;

JSON_Value *build_body(const char **fields, const field_type_t *field_types, size_t num_fields) {
    JSON_Value *body = json_value_init_object();
    JSON_Object *body_object = json_value_get_object(body);

    for (int i = 0; i < num_fields; i++) {
        char line[256] = {0};
        double num = 0.0;
        printf("%s=", fields[i]);
        fgets(line, 255, stdin);
        line[strcspn(line, "\n")] = 0;
        switch (field_types[i]) {
            case STRING:
                json_object_set_string(body_object, fields[i], line);
                break;
            case NUMBER:
                sscanf(line, "%lf", &num);
                json_object_set_number(body_object, fields[i], num);
                break;
        }

    }

    return body;
}

char *build_path(const char* path, const char *field, field_type_t type) {
    static char result[BUFFER_SIZE] = {0};

    // Read field from stdin
    char line[256] = {0};
    int num_value = 0;

    printf("%s=", field);
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;


    // Create API path
    switch (type) {
        case STRING:
            sprintf(result, "%s/%s", path, line);
            break;
        case NUMBER:
            sscanf(line, "%d", &num_value);
            sprintf(result, "%s/%d", path, num_value);
            break;
    }


    return result;
}

void login_admin(context_t *ctx) {
    // Read credentials from stdin
    const char *fields[] = {"username", "password"};
    field_type_t types[] = {STRING, STRING};

    JSON_Value *body = build_body(fields, types, 2);

    // Prepare request
    request_t req = {
        .method = "POST",
        .path = "/api/v1/tema/admin/login",
        .auth = false,
        .body = body,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, NONE, &req, &res)) {
        // Save admin cookie
        strcpy(ctx->admin_cookie, res->header.cookie);
        free_response(res);
    }
}

void logout_admin(context_t *ctx) {
    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/admin/logout",
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Handle response
    if (send_api(ctx, ADMIN, &req, NULL)) {
        // Delete admin cookie
        ctx->admin_cookie[0] = 0;
    }
}

void add_user(context_t *ctx) {
    // Read credentials from stdin
    const char *fields[] = {"username", "password"};
    field_type_t types[] = {STRING, STRING};

    JSON_Value *body = build_body(fields, types, 2);

    // Prepare request
    request_t req = {
        .method = "POST",
        .path = "/api/v1/tema/admin/users",
        .auth = false,
        .body = body,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, ADMIN, &req, NULL);
}

void get_users(context_t *ctx) {
    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/admin/users",
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = "Displaying users:",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, ADMIN, &req, &res)) {
        // Print users
        JSON_Object *body_object = json_value_get_object(res->body);
        JSON_Array *users = json_object_get_array(body_object, "users");
        size_t count = json_array_get_count(users);

        for (int i = 0; i < count; i++) {
            JSON_Value *user = json_array_get_value(users, i);
            JSON_Object *user_object = json_value_get_object(user);
            printf("#%d %s:%s\n",
                   (int) json_object_get_number(user_object, "id"),
                   json_object_get_string(user_object, "username"),
                   json_object_get_string(user_object, "password"));
        }
        free_response(res);
    }
}

void delete_user(context_t *ctx) {
    // Create path
    char *path = build_path("/api/v1/tema/admin/users", "username", STRING);

    if (strchr(path, ' ') != NULL) {
        printf("ERROR: Username can't contain spaces.");
        return;
    }

    // Prepare request
    request_t req = {
        .method = "DELETE",
        .path = path,
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, ADMIN, &req, NULL);
}

void login_user(context_t *ctx) {
    // Read credentials from stdin
    const char *fields[] = {"admin_username", "username", "password"};
    field_type_t types[] = {STRING, STRING, STRING};

    JSON_Value *body = build_body(fields, types, 3);

    // Prepare request
    request_t req = {
        .method = "POST",
        .path = "/api/v1/tema/user/login",
        .auth = false,
        .body = body,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, NONE, &req, &res)) {
        // Save user cookie
        strcpy(ctx->user_cookie, res->header.cookie);
        free_response(res);
    }

}

void logout_user(context_t *ctx) {
    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/user/logout",
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Handle response
    if (send_api(ctx, USER, &req, NULL)) {
        // Delete user cookie and JWT
        ctx->user_cookie[0] = 0;
        ctx->jwt[0] = 0;
    }
}

void get_access(context_t *ctx) {
    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/library/access",
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = "Got JWT Token",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, USER, &req, &res)) {
        // Get JWT
        strcpy(ctx->jwt, json_object_get_string(json_value_get_object(res->body), "token"));
        free_response(res);
    }
}

void get_movies(context_t *ctx) {
    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/library/movies",
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = "Displaying movies:",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, USER, &req, &res)) {
        // Print movies
        JSON_Object *body_object = json_value_get_object(res->body);
        JSON_Array *movies = json_object_get_array(body_object, "movies");
        size_t count = json_array_get_count(movies);

        for (int i = 0; i < count; i++) {
            JSON_Value *movie = json_array_get_value(movies, i);
            JSON_Object *movie_object = json_value_get_object(movie);
            printf("#%d %s\n",
                    (int) json_object_get_number(movie_object, "id"),
                    json_object_get_string(movie_object, "title"));
        }
        free_response(res);
    }
}

void add_movie(context_t *ctx) {
    // Read movie details from stdin
    const char *fields[] = {"title", "year", "description", "rating"};
    field_type_t types[] = {STRING, NUMBER, STRING, NUMBER};

    JSON_Value *body = build_body(fields, types, 4);

    // Prepare request
    request_t req = {
        .method = "POST",
        .path = "/api/v1/tema/library/movies",
        .auth = true,
        .body = body,

        .handle = true,
        .success_fallback = "Movie added.",
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, USER, &req, NULL);
}

void get_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Prepare request
    request_t req = {
        .method = "GET",
        .path = path,
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = "Displaying movie details:",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if(send_api(ctx, USER, &req, &res)) {
        JSON_Object *movie = json_value_get_object(res->body);
        printf("title: %s\n", json_object_get_string(movie, "title"));
        printf("year: %d\n", (int) json_object_get_number(movie, "year"));
        printf("description: %s\n", json_object_get_string(movie, "description"));
        printf("rating: %s\n", json_object_get_string(movie, "rating"));
        free_response(res);
    }
}

void delete_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Prepare request
    request_t req = {
        .method = "DELETE",
        .path = path,
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, USER, &req, NULL);
}

void update_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Read movie details from stdin
    const char *fields[] = {"title", "year", "description", "rating"};
    field_type_t types[] = {STRING, NUMBER, STRING, NUMBER};

    JSON_Value *body = build_body(fields, types, 4);

    // Prepare request
    request_t req = {
        .method = "PUT",
        .path = path,
        .auth = true,
        .body = body,

        .handle = true,
        .success_fallback = "Movie updated.",
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, USER, &req, NULL);
}

void get_collections(context_t *ctx) {

    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/library/collections",
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = "Displaying collections:",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if (send_api(ctx, USER, &req, &res)) {
        // Print collections
        JSON_Object *body_object = json_value_get_object(res->body);
        JSON_Array *collections = json_object_get_array(body_object, "collections");
        size_t count = json_array_get_count(collections);

        printf("SUCCESS: Displaying %zu collections\n", count);

        for (int i = 0; i < count; i++) {
            JSON_Value *collection = json_array_get_value(collections, i);
            JSON_Object *collection_object = json_value_get_object(collection);
            printf("#%d %s\n",
                    (int) json_object_get_number(collection_object, "id"),
                    json_object_get_string(collection_object, "title"));
        }
        free_response(res);
    }
}

void get_collection(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/collections", "id", NUMBER);

    // Prepare request
    request_t req = {
        .method = "GET",
        .path = path,
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = "Displaying collection details:",
        .error_fallback = NULL,
    };

    // Handle response
    response_t *res;

    if(send_api(ctx, USER, &req, &res)) {
        // Print collection
        JSON_Object *collection = json_value_get_object(res->body);
        printf("title: %s\n", json_object_get_string(collection, "title"));
        printf("owner: %s\n", json_object_get_string(collection, "owner"));

        JSON_Array *movies = json_object_get_array(collection, "movies");
        size_t count = json_array_get_count(movies);
        for (int i = 0; i < count; i++) {
            JSON_Value *movie = json_array_get_value(movies, i);
            JSON_Object *movie_object = json_value_get_object(movie);
            printf("#%d %s\n",
                    (int) json_object_get_number(movie_object, "id"),
                    json_object_get_string(movie_object, "title"));
        }
        free_response(res);
    }
}

bool create_collection(context_t *ctx, response_t **res) {
    // Read title from stdin
    const char *fields[] = {"title"};
    field_type_t types[] = {STRING};

    JSON_Value *body = build_body(fields, types, 1);

    // Prepare request
    request_t req = {
        .method = "POST",
        .path = "/api/v1/tema/library/collections",
        .auth = true,
        .body = body,

        .handle = false,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    return send_api(ctx, USER, &req, res);
}

bool update_collection(context_t *ctx, const char* method, int collection_id,
                        int movie_id, bool handle, response_t **res) {
    // Create collection API path
    char path[256] = {0};
    sprintf(path, "/api/v1/tema/library/collections/%d/movies", collection_id);

    // Build JSON body
    JSON_Value *body = json_value_init_object();
    JSON_Object *movie_object = json_value_get_object(body);

    json_object_set_number(movie_object, "id", movie_id);

    // Prepare request
    request_t req = {
        .method = method,
        .path = path,
        .auth = true,
        .body = body,

        .handle = handle,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    return send_api(ctx, USER, &req, res);
}

void add_collection(context_t *ctx) {
    // Create collection
    response_t *create_res;

    if (!create_collection(ctx, &create_res)) {
        printf("ERROR: [%d] Failed to create new collection\n",
                create_res->header.status);
        return;
    }

    // Retrieve collection id from response
    int collection_id = (int) json_object_get_number(json_value_get_object(create_res->body), "id");

    free_response(create_res);

    // Add movies

    char line[256] = {0};
    int num_movies = 0;
    printf("num_movies=");
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;
    sscanf(line, "%d", &num_movies);

    bool success = true;
    for (int i = 0; i < num_movies; i++) {
        int id = 0;
        printf("movie_id[%d]=", i);
        fgets(line, 255, stdin);
        line[strcspn(line, "\n")] = 0;
        sscanf(line, "%d", &id);

        if (!update_collection(ctx, "POST", collection_id, id, false, NULL)) {
            success = false;
        }


    }

    if (!success) {
        printf("ERROR: Failed to add some movies to collection.\n");
    } else {
        printf("SUCCESS: Created new collection.\n");
    }

}

void delete_collection(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/collections", "id", NUMBER);

    // Prepare request
    request_t req = {
        .method = "DELETE",
        .path = path,
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, USER, &req, NULL);
}

void add_movie_to_collection(context_t *ctx) {
    // Read ids from stdin
    char line[256] = {0};
    int collection_id = 0;
    int movie_id = 0;

    printf("collection_id=");
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;
    sscanf(line, "%d", &collection_id);

    printf("movie_id=");
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;
    sscanf(line, "%d", &movie_id);

    update_collection(ctx, "POST", collection_id, movie_id, true, NULL);
}

void delete_movie_from_collection(context_t *ctx) {
    // Read ids from stdin
    char line[256] = {0};
    int collection_id = 0;
    int movie_id = 0;

    printf("collection_id=");
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;
    sscanf(line, "%d", &collection_id);

    printf("movie_id=");
    fgets(line, 255, stdin);
    line[strcspn(line, "\n")] = 0;
    sscanf(line, "%d", &movie_id);

    // Create API path
    char path[256] = {0};
    sprintf(path, "/api/v1/tema/library/collections/%d/movies/%d", collection_id, movie_id);

    // Prepare request
    request_t req = {
        .method = "DELETE",
        .path = path,
        .auth = true,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Make request
    send_api(ctx, USER, &req, NULL);
}

// Utility for purging the test users from the database
void purge_users(context_t *ctx) {
    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send users get
    response_t *get_users_response;


    // Prepare request
    request_t req = {
        .method = "GET",
        .path = "/api/v1/tema/admin/users",
        .auth = false,
        .body = NULL,

        .handle = true,
        .success_fallback = NULL,
        .error_fallback = NULL,
    };

    // Handle response
    if (!send_api(ctx, ADMIN, &req, &get_users_response)) {
        printf("ERROR: [%d] %s\n",
                get_users_response->header.status,
                json_object_get_string(json_value_get_object(get_users_response->body),"error"));
        return;
    }

    JSON_Object *body_object = json_value_get_object(get_users_response->body);
    JSON_Array *users = json_object_get_array(body_object, "users");
    size_t count = json_array_get_count(users);

    printf("Preparing to purge %zu users\n", count);

    for (int i = 0; i < count; i++) {
        JSON_Object *user = json_array_get_object(users, i);
        const char *username = json_object_get_string(user, "username");

        // Create path
        char path[256] = {0};
        sprintf(path, "/api/v1/tema/admin/users/%s", username);

        // Prepare request
        request_t req = {
            .method = "DELETE",
            .path = path,
            .auth = false,
            .body = NULL,

            .handle = true,
            .success_fallback = NULL,
            .error_fallback = NULL,
        };

        // Make request
        send_api(ctx, ADMIN, &req, NULL);
    }

    free_response(get_users_response);
}