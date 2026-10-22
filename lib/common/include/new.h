#ifndef COMMON_NEW_H
#define COMMON_NEW_H

#include <stddef.h>

inline void *operator new(size_t, void *place) noexcept { return place; }
inline void *operator new[](size_t, void *place) noexcept { return place; }

#endif // COMMON_NEW_H
