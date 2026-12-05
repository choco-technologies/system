#ifndef SYSTEM_METRICS_H
#define SYSTEM_METRICS_H

#include "dmod.h"
#include "dmosi.h"

#define SYSTEM_GRAPH_SAMPLES 16
#define SYSTEM_MODULE_ROWS 12
#define SYSTEM_HEAP_ROWS 6
#define SYSTEM_DISK_ROWS 4

typedef struct
{
    dmosi_thread_t thread;
    uint64_t runtime_ms;
} system_cpu_sample_t;

typedef struct
{
    system_cpu_sample_t *previous;
    size_t previous_count;
    Dmod_Timestamp_t at;
} system_cpu_t;

typedef struct
{
    char name[DMOD_MAX_MODULE_NAME_LENGTH + 1];
    char version[DMOD_MAX_VERSION_LENGTH + 1];
    char path[DMOD_MAX_PATH_LENGTH];
    Dmod_FileSize_t file_size;
} system_module_t;

typedef struct
{
    system_module_t *items;
    size_t count;
} system_modules_t;

/* A single fully busy thread uses 100%. The result can exceed 100% on SMP. */
int system_cpu_update(system_cpu_t *cpu);
bool system_modules_read(system_modules_t *modules);
bool system_storage_mount(const char *path);

#endif
