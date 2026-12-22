#pragma once
// Like assert(), but it stays in optimized builds. There assert() disappears together with the call
// inside it, which left these tests passing without running anything, or waiting for data never sent.
#include <cstdio>
#include <cstdlib>

#define CHECK(condition)                                                                        \
    do {                                                                                        \
        if (!(condition)) {                                                                     \
            std::fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition);  \
            std::fflush(stderr);                                                                \
            std::_Exit(1);                                                                      \
        }                                                                                       \
    } while (0)
