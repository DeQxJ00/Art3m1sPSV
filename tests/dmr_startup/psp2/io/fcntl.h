#pragma once

#define SCE_O_RDONLY 1
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 0x0200

int sceIoOpen(const char *path, int flags, int mode);
int sceIoClose(int fd);
int sceIoRemove(const char *path);
