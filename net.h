#ifndef GUESS_NET_H
#define GUESS_NET_H

#include <stdlib.h>

enum { MAX_GUESS = 100 };
enum Reply { CORRECT = 1, HIGHER, LOWER, INVALID };

static inline int parse_port(const char *text)
{
    char *end;
    long port = strtol(text, &end, 10);

    if (end == text || *end != '\0' || port < 1 || port > 65535)
        return 0;

    return (int)port;
}

#endif
