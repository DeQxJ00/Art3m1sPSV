#include "dmr_startup.h"
#include <psp2/io/fcntl.h>
#include <psp2/kernel/sysmem.h>
#include <reent.h>

enum { MiB = 1024 * 1024, StockHeap = 320 * MiB, GrowRequest = 16 * MiB };
static const char dmr_flag_path[] = "ux0:data/art3m1s-gxm/dmr.on";
static const unsigned int vita_no_entry = 0x80010002u; // SCE_ERROR_ERRNO_ENOENT

unsigned int _newlib_heap_size_user = StockHeap;
DmrStartupResult dmr_startup;

int sceAppMgrGrowMemory(SceSize size, int kill_mini_apps);
void __real__init_vita_heap(void);
void _free_vita_heap(void);

int dmr_read_setting(void)
{
    int flag = sceIoOpen(dmr_flag_path, SCE_O_RDONLY, 0);
    if (flag < 0)
        return (unsigned int)flag == vita_no_entry ? 0 : flag;
    sceIoClose(flag);
    return 1;
}

int dmr_save_setting(int enabled)
{
    if (enabled) {
        int flag = sceIoOpen(dmr_flag_path, SCE_O_WRONLY | SCE_O_CREAT, 0666);
        return flag < 0 ? flag : sceIoClose(flag);
    }

    int result = sceIoRemove(dmr_flag_path);
    return (unsigned int)result == vita_no_entry ? 0 : result;
}

static unsigned int dmr_extra_heap(void)
{
    int enabled = dmr_read_setting();
    if (enabled <= 0) {
        if (enabled < 0)
            dmr_startup.status = "setting-read-failed";
        return 0;
    }

    SceKernelFreeMemorySizeInfo before = {.size = sizeof(before)};
    SceKernelFreeMemorySizeInfo after = {.size = sizeof(after)};
    dmr_startup.status = "query-failed";
    if (sceKernelGetFreeMemorySize(&before) < 0 || before.size_user < 0)
        return 0;
    dmr_startup.free_before = before.size_user;

    dmr_startup.grow_result = sceAppMgrGrowMemory(GrowRequest, 0);
    if (dmr_startup.grow_result < 0) {
        dmr_startup.status = "grow-failed";
        return 0;
    }

    if (sceKernelGetFreeMemorySize(&after) < 0 || after.size_user < 0)
        return 0;
    dmr_startup.free_after = after.size_user;

    // Measure usable USER_RW growth even when the API reports success.
    int growth = after.size_user - before.size_user;
    if (growth < MiB) {
        dmr_startup.status = "no-growth";
        return 0;
    }
    if (growth > GrowRequest)
        growth = GrowRequest;
    dmr_startup.status = "expanded";
    return (unsigned int)(growth / MiB) * MiB;
}

void __wrap__init_vita_heap(void)
{
    // This runs before libc has a heap. Only use allocation-free system calls here.
    dmr_startup = (DmrStartupResult){.status = "disabled"};
    unsigned int extra = dmr_extra_heap();
    _newlib_heap_size_user = StockHeap + extra;
    __real__init_vita_heap();
    if (extra == 0)
        return;

    // The heap may have failed to allocate, and newlib has not initialized thread reentrancy yet.
    struct _reent probe = {0};
    if (_sbrk_r(&probe, 0) == (void *)-1) {
        _free_vita_heap();
        _newlib_heap_size_user = StockHeap;
        __real__init_vita_heap();
        dmr_startup.status = "heap-fallback";
    }
}
