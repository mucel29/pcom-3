#ifndef API_H
#define API_H

#include "request.h"


typedef void (*api_call_t) (context_t *ctx);

typedef struct {
    const char *cmd;
    const api_call_t handle;
} d_table_entry_t;

typedef struct {
    size_t size;
    const d_table_entry_t *entries;
} d_table_t;

const d_table_entry_t *find_entry(const d_table_t *table, const char *cmd);

void login_admin(context_t *ctx);
void logout_admin(context_t *ctx);

void add_user(context_t *ctx);
void get_users(context_t *ctx);
void delete_user(context_t *ctx);
void purge_users(context_t *ctx);

void login_user(context_t *ctx);
void logout_user(context_t *ctx);

void get_access(context_t *ctx);

void get_movies(context_t *ctx);
void add_movie(context_t *ctx);
void get_movie(context_t *ctx);
void delete_movie(context_t *ctx);
void update_movie(context_t *ctx);

void get_collections(context_t *ctx);
void get_collection(context_t *ctx);
void add_collection(context_t *ctx);
void delete_collection(context_t *ctx);
void add_movie_to_collection(context_t *ctx);
void delete_movie_from_collection(context_t *ctx);

#endif //API_H
