#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"
#include "api.h"


int main() {
    context_t ctx = {0};
    ctx.cookie = ctx.admin_cookie;

    d_table_entry_t entries[] = {
        {"login_admin", login_admin},
        {"logout_admin", logout_admin},
        {"get_users", get_users},
        {"add_user", add_user},
        {"delete_user", delete_user},
        {"login", login_user},
        {"logout", logout_user},
        {"get_access", get_access},
        {"get_movies", get_movies},
        {"get_movie", get_movie},
        {"add_movie", add_movie},
        {"delete_movie", delete_movie},
        {"update_movie", update_movie},
        {"get_collections", get_collections},
        {"get_collection", get_collection},
        {"add_collection", add_collection},
        {"delete_collection", delete_collection},
        {"add_movie_to_collection", add_movie_to_collection},
        {"delete_movie_from_collection", delete_movie_from_collection},
        {"purge", purge_users}
    };

    d_table_t table = {
        .size = 20,
        .entries = entries
    };

    char line[256] = {0};
    while(fgets(line, 255, stdin) && strcmp(line, "exit\n") != 0) {
        // Remove trailing \n
        line[strcspn(line, "\n")] = 0;
        const d_table_entry_t *entry = find_entry(&table, line);
         if (entry != NULL) {
             entry->handle(&ctx);
         } else {
            printf("Unknown command.\n");
            return 0;
        }
    }

}