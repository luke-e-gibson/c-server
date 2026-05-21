#pragma once
#include <stdio.h>

#define RETURN_IF_NULL(ptr, msg, ret) do { \
    if ((ptr) == NULL) { \
        fprintf(stderr, "%s\n", (msg)); \
        return (ret); \
    } \
} while(0)

#define RETURN_VOID_IF_NULL(ptr, msg) do { \
    if ((ptr) == NULL) { \
        fprintf(stderr, "%s\n", (msg)); \
        return; \
    } \
} while(0)

#define LOG_ERROR(msg) fprintf(stderr, "ERROR: %s\n", (msg))
#define LOG_INFO(msg) fprintf(stdout, "INFO: %s\n", (msg))
#define LOG_DEBUG(msg) fprintf(stdout, "DEBUG: %s\n", (msg))