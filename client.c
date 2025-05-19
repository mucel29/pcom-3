#include "client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "utils.h"
#include "parson.h"
#include "requests.h"

void login(context_t *ctx) {

    // Read credentials from stdin
    char user[256] = {0};
    char pass[256] = {0};

    printf("username=");
    fgets(user, 255, stdin);
    user[strcspn(user, "\n")] = 0;
    printf("password=");
    fgets(pass, 255, stdin);
    pass[strcspn(pass, "\n")] = 0;

    // Construct request body
    JSON_Value *body = json_value_init_object();
    JSON_Object *body_object = json_value_get_object(body);
    json_object_set_string(body_object, "username", user);
    json_object_set_string(body_object, "password", pass);


    request_t *response = send_request(ctx, "POST", "/api/v1/tema/admin/login", body);
    json_value_free(body);

    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }

    free_request(response);
}

void logout(context_t *ctx) {
    request_t *response = send_request(ctx, "GET", "/api/v1/tema/admin/logout", NULL);
    if (response->header.status == 200) {
        printf("SUCCESS: %s\n", json_object_get_string(json_value_get_object(response->body), "message"));
    } else {
        printf("ERROR: [%d] %s\n", response->header.status, json_object_get_string(json_value_get_object(response->body), "error"));
    }
    free_request(response);
}

int main() {
    context_t ctx = {0};

    char line[256] = {0};
    while(fgets(line, 255, stdin) && strcmp(line, "exit\n") != 0) {
        // Remove trailing \n
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, "login_admin") == 0) {
            login(&ctx);
        } else if (strcmp(line, "logout") == 0) {
            logout(&ctx);
        } else {
            printf("Unknown command.\n");
            return 0;
        }
    }

}