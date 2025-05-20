#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "utils.h"
#include "parson.h"
#include "requests.h"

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

JSON_Value *build_array(const char* array_name, size_t count, field_type_t field_type) {
    JSON_Value *root = json_value_init_array();
    JSON_Array *array = json_value_get_array(root);

    char line[256] = {0};
    double num = 0.0;

    for (int i = 0; i < count; i++) {
        printf("%s[%d]=", array_name, i);
        fgets(line, 255, stdin);
        line[strcspn(line, "\n")] = 0;
        switch (field_type) {
            case STRING:
                 json_array_append_string(array, line);
                 break;
            case NUMBER:
                sscanf(line, "%lf", &num);
                json_array_append_number(array, num);
                break;
        }
    }

    return root;
}

char *build_path(const char* path, const char *field, field_type_t type) {
    static char result[256] = {0};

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

void login(context_t *ctx) {

    // Read credentials from stdin
    const char *fields[] = {"username", "password"};
    field_type_t types[] = {STRING, STRING};

    JSON_Value *body = build_body(fields, types, 2);

    // Set cookie pointer as NULL (in case for fake login attempt)
    ctx->cookie = NULL;

    // Send admin login request
    request_t *response = send_request(ctx, "POST", "/api/v1/tema/admin/login", false, body);
    json_value_free(body);

    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));

        // Copy admin cookie
        strcpy(ctx->admin_cookie, response->header.cookie);
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void logout(context_t *ctx) {
    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    request_t *response = send_request(ctx, "GET", "/api/v1/tema/admin/logout", false, NULL);
    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
        // Clear admin cookie
        ctx->admin_cookie[0] = 0;
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

void add_user(context_t *ctx) {
    // Read credentials from stdin
    const char *fields[] = {"username", "password"};
    field_type_t types[] = {STRING, STRING};

    JSON_Value *body = build_body(fields, types, 2);

    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send user add request
    request_t *response = send_request(ctx, "POST", "/api/v1/tema/admin/users", false, body);
    json_value_free(body);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void get_users(context_t *ctx) {
    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send users get
    request_t *response = send_request(ctx, "GET", "/api/v1/tema/admin/users", false, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        // Print users
        JSON_Object *body_object = json_value_get_object(response->body);
        JSON_Array *users = json_object_get_array(body_object, "users");
        size_t count = json_array_get_count(users);

        printf("SUCCESS: Displaying %zu users\n", count);

        for (int i = 0; i < count; i++) {
            JSON_Value *user = json_array_get_value(users, i);
            JSON_Object *user_object = json_value_get_object(user);
            printf("#%d %s:%s\n", (int) json_object_get_number(user_object, "id"), json_object_get_string(user_object, "username"), json_object_get_string(user_object, "password"));
        }


    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void delete_user(context_t *ctx) {
    // Create path
    char *path = build_path("/api/v1/tema/admin/users", "username", STRING);

    if (strchr(path, ' ') != NULL) {
        printf("ERROR: Username can't contain spaces.");
        return;
    }

    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send user add request
    request_t *response = send_request(ctx, "DELETE", path, false, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void user_login(context_t *ctx) {
    // Read credentials from stdin
    const char *fields[] = {"admin_username", "username", "password"};
    field_type_t types[] = {STRING, STRING, STRING};

    JSON_Value *body = build_body(fields, types, 3);

    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send admin login request
    request_t *response = send_request(ctx, "POST", "/api/v1/tema/user/login", false, body);
    json_value_free(body);

    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
        // Print whole body
        char *serialized = json_serialize_to_string(response->body);
        LOG("response body: %s", serialized);

        // Save user cookie
        strcpy(ctx->user_cookie, response->header.cookie);

    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);

}

void user_logout(context_t *ctx) {
    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "GET", "/api/v1/tema/user/logout", false, NULL);
    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);

    // Clear user cookie and JWT
    ctx->user_cookie[0] = 0;
    ctx->jwt[0] = 0;
}

void get_access(context_t *ctx) {
    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    // Send user request
    request_t *response = send_request(ctx, "GET", "/api/v1/tema/library/access", false, NULL);

    if (response->header.status == 200) {
        printf("SUCCESS: Got JWT Token\n");
        // Get JWT
        strcpy(ctx->jwt, json_object_get_string(json_value_get_object(response->body), "token"));

    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void get_movies(context_t *ctx) {
    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    // Send movies get
    request_t *response = send_request(ctx, "GET", "/api/v1/tema/library/movies", true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        // Print movies
        JSON_Object *body_object = json_value_get_object(response->body);
        JSON_Array *movies = json_object_get_array(body_object, "movies");
        size_t count = json_array_get_count(movies);

        printf("SUCCESS: Displaying %zu movies\n", count);

        for (int i = 0; i < count; i++) {
            JSON_Value *movie = json_array_get_value(movies, i);
            JSON_Object *movie_object = json_value_get_object(movie);
            printf("#%d %s\n", (int) json_object_get_number(movie_object, "id"), json_object_get_string(movie_object, "title"));
        }


    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void add_movie(context_t *ctx) {
    // Read movie details from stdin
    const char *fields[] = {"title", "year", "description", "rating"};
    field_type_t types[] = {STRING, NUMBER, STRING, NUMBER};

    JSON_Value *body = build_body(fields, types, 4);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "POST", "/api/v1/tema/library/movies", true, body);
    json_value_free(body);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: Movie added.\n");
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);

}

void get_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "GET", path, true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: Displaying movie details\n");

        JSON_Object *movie = json_value_get_object(response->body);
        printf("title: %s\n", json_object_get_string(movie, "title"));
        printf("year: %d\n", (int) json_object_get_number(movie, "year"));
        printf("description: %s\n", json_object_get_string(movie, "description"));
        printf("rating: %s\n", json_object_get_string(movie, "rating"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

void delete_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "DELETE", path, true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));

    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

void update_movie(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/movies", "id", NUMBER);

    // Read movie details from stdin
    const char *fields[] = {"title", "year", "description", "rating"};
    field_type_t types[] = {STRING, NUMBER, STRING, NUMBER};

    JSON_Value *body = build_body(fields, types, 4);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "PUT", path, true, body);
    json_value_free(body);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: Movie updated.\n");
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);

}

void get_collections(context_t *ctx) {
    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    // Send movies get
    request_t *response = send_request(ctx, "GET", "/api/v1/tema/library/collections", true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        // Print movies
        JSON_Object *body_object = json_value_get_object(response->body);
        JSON_Array *collections = json_object_get_array(body_object, "collections");
        size_t count = json_array_get_count(collections);

        printf("SUCCESS: Displaying %zu collections\n", count);

        for (int i = 0; i < count; i++) {
            JSON_Value *collection = json_array_get_value(collections, i);
            JSON_Object *collection_object = json_value_get_object(collection);
            printf("#%d %s\n", (int) json_object_get_number(collection_object, "id"), json_object_get_string(collection_object, "title"));
        }
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void get_collection(context_t *ctx) {
    // Create API path
    char *path= build_path("/api/v1/tema/library/collections", "id", NUMBER);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "GET", path, true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: Displaying collection details\n");

        JSON_Object *collection = json_value_get_object(response->body);
        printf("title: %s\n", json_object_get_string(collection, "title"));
        printf("owner: %s\n", json_object_get_string(collection, "owner"));

        JSON_Array *movies = json_object_get_array(collection, "movies");
        size_t count = json_array_get_count(movies);
        for (int i = 0; i < count; i++) {
            JSON_Value *movie = json_array_get_value(movies, i);
            JSON_Object *movie_object = json_value_get_object(movie);
            printf("#%d %s\n", (int) json_object_get_number(movie_object, "id"), json_object_get_string(movie_object, "title"));
        }

    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

request_t *create_collection(context_t *ctx) {
    // Read title from stdin
    const char *fields[] = {"title"};
    field_type_t types[] = {STRING};

    JSON_Value *body = build_body(fields, types, 1);

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    return send_request(ctx, "POST", "/api/v1/tema/library/collections", true, body);
}

request_t *update_collection(context_t *ctx, const char* method, int collection_id, int movie_id) {
    // Create collection API path
    char path[256] = {0};
    sprintf(path, "/api/v1/tema/library/collections/%d/movies", collection_id);

    // Build JSON body
    JSON_Value *body = json_value_init_object();
    JSON_Object *movie_object = json_value_get_object(body);

    json_object_set_number(movie_object, "id", movie_id);

    request_t *response = send_request(ctx, method, path, true, body);
    json_value_free(body);

    return response;
}

// TODO: create collection, then check if each movie is valid or not, display error?
void add_collection(context_t *ctx) {
    request_t *create_req = create_collection(ctx);
    if (create_req->header.status < 200 || create_req->header.status >= 300) {
        printf("ERROR: %s\n", json_object_get_string(json_value_get_object(create_req->body), "error"));
        free_request(create_req);
        return;
    }

    // Retrieve collection id from response
    int collection_id = (int) json_object_get_number(json_value_get_object(create_req->body), "id");

    free_request(create_req);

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

        // Cookie is still set to user cookie from the collection create request
        request_t *movie_add_response = update_collection(ctx, "POST", collection_id, id);

        if (create_req->header.status < 200 || create_req->header.status >= 300) {
            success = false;
        }

        free_request(movie_add_response);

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

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "DELETE", path, true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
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

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = update_collection(ctx, "POST", collection_id, movie_id);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: %s\n", json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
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

    // Use user cookie
    ctx->cookie = ctx->user_cookie;

    request_t *response = send_request(ctx, "DELETE", path, true, NULL);

    if (response->header.status >= 200 && response->header.status < 300) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: %s\n", json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

// TODO: use content-length to parse json instead of fixed buffer

// Utility for purging the test users from the database
void purge_users(context_t *ctx) {
    // Use admin cookie
    ctx->cookie = ctx->admin_cookie;

    // Send users get
    request_t *get_users_response = send_request(ctx, "GET", "/api/v1/tema/admin/users", false, NULL);

    if (get_users_response->header.status < 200 || get_users_response->header.status >= 300) {
        printf("ERROR: [%d] %s\n", get_users_response->header.status, json_object_get_string(json_value_get_object(get_users_response->body), "error"));
        free_request(get_users_response);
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

        // Send user delete request
        request_t *response = send_request(ctx, "DELETE", path, false, NULL);

        if (response->header.status >= 200 && response->header.status < 300) {
            printf("SUCCESS: Deleted %s\n", username);
        } else {
            printf("ERROR: [%d] Failed to delete %s \n", response->header.status, username);
        }

        free_request(response);

    }

    free_request(get_users_response);
}

int main() {
    context_t ctx = {0};
    ctx.cookie = ctx.admin_cookie;

    char line[256] = {0};
    while(fgets(line, 255, stdin) && strcmp(line, "exit\n") != 0) {
        // Remove trailing \n
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, "login_admin") == 0) {
            login(&ctx);
        } else if (strcmp(line, "logout_admin") == 0) {
            logout(&ctx);
        } else if (strcmp(line, "add_user") == 0) {
            add_user(&ctx);
        } else if (strcmp(line, "get_users") == 0) {
            get_users(&ctx);
        } else if (strcmp(line, "delete_user") == 0) {
            delete_user(&ctx);
        } else if (strcmp(line, "login") == 0) {
            user_login(&ctx);
        } else if (strcmp(line, "logout") == 0) {
            user_logout(&ctx);
        } else if (strcmp(line, "get_access") == 0) {
            get_access(&ctx);
        } else if (strcmp(line, "get_movies") == 0) {
            get_movies(&ctx);
        } else if (strcmp(line, "get_movie") == 0) {
            get_movie(&ctx);
        } else if (strcmp(line, "add_movie") == 0) {
            add_movie(&ctx);
        } else if (strcmp(line, "delete_movie") == 0) {
            delete_movie(&ctx);
        } else if (strcmp(line, "update_movie") == 0) {
            update_movie(&ctx);
        } else if (strcmp(line, "get_collections") == 0) {
            get_collections(&ctx);
        } else if (strcmp(line, "get_collection") == 0) {
            get_collection(&ctx);
        } else if (strcmp(line, "add_collection") == 0) {
            add_collection(&ctx);
        } else if (strcmp(line, "delete_collection") == 0) {
            delete_collection(&ctx);
        } else if (strcmp(line, "add_movie_to_collection") == 0) {
            add_movie_to_collection(&ctx);
        } else if (strcmp(line, "delete_movie_from_collection") == 0) {
            delete_movie_from_collection(&ctx);
        } else if (strcmp(line, "purge") == 0) {
            purge_users(&ctx);
        } else {
            printf("Unknown command.\n");
            return 0;
        }
    }

}