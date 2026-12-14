#pragma once

#include <stddef.h>

struct _reent {
    int _errno;
};

void *_sbrk_r(struct _reent *reent, ptrdiff_t increment);
