#ifndef UTILS_H
#define UTILS_H

#define SERVER_ADDR "63.32.125.183"
#define SERVER_PORT 8081

#define ENABLE_LOGGING

#define BUFFER_SIZE 2048

#define DIE(condition, msg, ...) {                                                                         \
        if ((condition)) {                                                                                 \
            fprintf(stderr, "[%s:%d] (%s): " msg "\n", __FILE__, __LINE__, __func__, ##__VA_ARGS__);       \
            perror("");                                                                                    \
            exit(1);                                                                                       \
        }                                                                                                  \
}


#ifdef ENABLE_LOGGING
    #define LOG(msg, ...) {                                                                              \
        fprintf(stderr, "[%s:%d] (%s): " msg "\n", __FILE__, __LINE__, __func__, ##__VA_ARGS__);         \
    }
#else
    #define LOG(msg, ...)
#endif

char* trim(char *str);

#endif // UTILS_H