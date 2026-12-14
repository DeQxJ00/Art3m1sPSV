#include "dmr_startup.h"
#include <psp2/io/fcntl.h>
#include <psp2/kernel/sysmem.h>
#include <assert.h>
#include <errno.h>
#include <reent.h>
#include <stdio.h>
#include <string.h>

enum { MiB = 1024 * 1024, StockHeap = 320 * MiB, GrowRequest = 16 * MiB };

extern unsigned int _newlib_heap_size_user;
void __wrap__init_vita_heap(void);

static int enabled, grow_result, free_memory[2], fail_larger_heap;
static int opens, closes, reads, grows, inits, frees, checks;
static int flag_failure;
static unsigned int heap_sizes[2];

int sceIoOpen(const char *path, int flags, int mode)
{
    assert(strcmp(path, "ux0:data/art3m1s-gxm/dmr.on") == 0);
    ++opens;
    if (flags == SCE_O_RDONLY)
        assert(mode == 0);
    else
        assert(flags == (SCE_O_WRONLY | SCE_O_CREAT) && mode == 0666);
    if (flag_failure)
        return flag_failure;
    if (flags == (SCE_O_WRONLY | SCE_O_CREAT))
        enabled = 1;
    return enabled ? 5 : (int)0x80010002u;
}

int sceIoClose(int fd)
{
    assert(fd == 5);
    ++closes;
    return 0;
}

int sceIoRemove(const char *path)
{
    assert(strcmp(path, "ux0:data/art3m1s-gxm/dmr.on") == 0);
    if (flag_failure)
        return flag_failure;
    if (!enabled)
        return (int)0x80010002u;
    enabled = 0;
    return 0;
}

int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *info)
{
    assert(info->size == sizeof(*info) && reads < 2 && grows == reads && inits == 0);
    int available = free_memory[reads++];
    if (available < 0)
        return -1;
    info->size_user = available;
    return 0;
}

int sceAppMgrGrowMemory(SceSize size, int kill_mini_apps)
{
    assert(size == GrowRequest && kill_mini_apps == 0);
    assert(reads == 1 && grows++ == 0 && inits == 0);
    return grow_result;
}

void __real__init_vita_heap(void)
{
    assert(inits < 2 && inits == frees);
    heap_sizes[inits++] = _newlib_heap_size_user;
}

void *_sbrk_r(struct _reent *probe, ptrdiff_t increment)
{
    assert(increment == 0 && inits == 1 && checks++ == 0);
    if (fail_larger_heap) {
        probe->_errno = ENOMEM;
        return (void *)-1;
    }
    return heap_sizes;
}

void _free_vita_heap(void)
{
    assert(frees++ == 0 && inits == 1 && checks == 1);
}

static void check(int opt_in, int result, int before, int after, int fail_heap,
                  const char *status, unsigned int first_heap, unsigned int final_heap,
                  int expected_reads, int expected_grows)
{
    enabled = opt_in > 0;
    flag_failure = opt_in < 0 ? -13 : 0;
    grow_result = result;
    free_memory[0] = before;
    free_memory[1] = after;
    fail_larger_heap = fail_heap;
    opens = closes = reads = grows = inits = frees = checks = 0;
    _newlib_heap_size_user = StockHeap;
    __wrap__init_vita_heap();
    assert(strcmp(dmr_startup.status, status) == 0);
    assert(dmr_startup.grow_result == (expected_grows ? result : 0));
    assert(dmr_startup.free_before == (before > 0 ? before : 0));
    assert(dmr_startup.free_after == (after > 0 ? after : 0));
    assert(opens == 1 && closes == (opt_in > 0) && reads == expected_reads && grows == expected_grows);
    assert(checks == (first_heap > StockHeap));
    assert(inits == 1 + fail_heap && frees == fail_heap);
    assert(heap_sizes[0] == first_heap && heap_sizes[inits - 1] == final_heap);
    assert(_newlib_heap_size_user == final_heap);
}

int main(void)
{
    assert(_newlib_heap_size_user == StockHeap);
    check(0, 0, 0, 0, 0, "disabled", StockHeap, StockHeap, 0, 0);
    check(-1, 0, 0, 0, 0, "setting-read-failed", StockHeap, StockHeap, 0, 0);
    check(1, 0, -1, 0, 0, "query-failed", StockHeap, StockHeap, 1, 0);
    check(1, -22, 350 * MiB, 0, 0, "grow-failed", StockHeap, StockHeap, 1, 1);
    check(1, 0, 350 * MiB, -1, 0, "query-failed", StockHeap, StockHeap, 2, 1);
    check(1, 0, 350 * MiB, 350 * MiB, 0, "no-growth", StockHeap, StockHeap, 2, 1);
    check(1, 0, 350 * MiB, 349 * MiB, 0, "no-growth", StockHeap, StockHeap, 2, 1);
    check(1, 0, 350 * MiB, 350 * MiB + 4096, 0, "no-growth", StockHeap, StockHeap, 2, 1);
    check(1, 0, 350 * MiB, 357 * MiB + 4096, 0, "expanded", 327 * MiB, 327 * MiB, 2, 1);
    check(1, 0, 350 * MiB, 370 * MiB, 0, "expanded", 336 * MiB, 336 * MiB, 2, 1);
    check(1, 0, 350 * MiB, 366 * MiB, 1, "heap-fallback", 336 * MiB, StockHeap, 2, 1);
    assert(dmr_read_setting() == 1);
    assert(dmr_save_setting(0) == 0 && dmr_read_setting() == 0);
    assert(dmr_save_setting(0) == 0 && dmr_read_setting() == 0);
    assert(dmr_save_setting(1) == 0 && dmr_read_setting() == 1);
    flag_failure = -13;
    assert(dmr_save_setting(0) == -13 && dmr_read_setting() == -13);
    flag_failure = 0;
    assert(dmr_read_setting() == 1);
    puts("DMR startup tests passed");
    return 0;
}
