#pragma once

typedef unsigned int SceSize;

typedef struct {
    int size;
    int size_user;
    int size_cdram;
    int size_phycont;
} SceKernelFreeMemorySizeInfo;

int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *info);
