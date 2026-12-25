#pragma once
#include <cstdio>

inline int failures = 0;
inline int checks = 0;

#define CHECK(what)                                                        \
    do {                                                                   \
        checks++;                                                          \
        if (!(what)) {                                                     \
            failures++;                                                    \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what);    \
        }                                                                  \
    } while (0)

inline int report(const char *name) {
    std::printf("%s: %d checks, %d failed\n", name, checks, failures);
    return failures ? 1 : 0;
}
