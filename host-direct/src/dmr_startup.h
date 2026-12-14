#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *status;
    int grow_result;
    int free_before;
    int free_after;
} DmrStartupResult;

extern DmrStartupResult dmr_startup;

// Returns 1 when enabled, 0 when disabled, or a negative I/O error.
int dmr_read_setting(void);
int dmr_save_setting(int enabled);

#ifdef __cplusplus
}
#endif
