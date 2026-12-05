#include "system_metrics.h"
#include <errno.h>
#include <string.h>

int system_cpu_update(system_cpu_t *cpu)
{
    size_t capacity = dmosi_thread_get_all(NULL, 0);
    if (capacity == 0)
        return -ENODATA;

    dmosi_thread_t *threads = Dmod_Malloc(capacity * sizeof(*threads));
    system_cpu_sample_t *samples = Dmod_Malloc(capacity * sizeof(*samples));
    if (samples == NULL || threads == NULL)
    {
        Dmod_Free(samples);
        Dmod_Free(threads);
        return -ENOMEM;
    }

    size_t thread_count = dmosi_thread_get_all(threads, capacity);
    Dmod_Timestamp_t now = Dmod_GetUptime();
    size_t count = 0;
    uint64_t busy_ms = 0;
    bool measured = false;
    for (size_t i = 0; i < thread_count; ++i)
    {
        dmosi_thread_info_t info;
        if (dmosi_thread_get_info(threads[i], &info) != 0 || info.state == DMOSI_THREAD_STATE_TERMINATED)
            continue;

        measured = measured || info.runtime_ms > 0;
        samples[count++] = (system_cpu_sample_t){ threads[i], info.runtime_ms };
        for (size_t j = 0; j < cpu->previous_count; ++j)
        {
            if (cpu->previous[j].thread == threads[i])
            {
                if (info.runtime_ms >= cpu->previous[j].runtime_ms)
                    busy_ms += info.runtime_ms - cpu->previous[j].runtime_ms;
                break;
            }
        }
    }

    Dmod_Free(threads);
    Dmod_Free(cpu->previous);
    int percent = -ENODATA;
    if (cpu->at != 0 && now > cpu->at && measured)
    {
        uint64_t period = now - cpu->at;
        percent = (int)((100 * busy_ms + period / 2) / period);
    }
    cpu->previous = samples;
    cpu->previous_count = count;
    cpu->at = now;
    return percent;
}

static bool append_module(system_modules_t *modules, size_t *capacity,
                          const Dmod_ModuleNode_t *node, Dmod_FileSize_t size)
{
    const Dmod_ModuleHeader_t *header = &node->header;
    for (size_t i = 0; i < modules->count; ++i)
    {
        if (strncmp(modules->items[i].name, header->Name, sizeof(header->Name)) == 0 &&
            strncmp(modules->items[i].version, header->Version, sizeof(header->Version)) == 0)
            return true;
    }

    if (modules->count == *capacity)
    {
        size_t next = *capacity == 0 ? 32 : *capacity * 2;
        system_module_t *items = Dmod_Realloc(modules->items, next * sizeof(*items));
        if (items == NULL)
            return false;
        modules->items = items;
        *capacity = next;
    }

    system_module_t *item = &modules->items[modules->count++];
    memset(item, 0, sizeof(*item));
    memcpy(item->name, header->Name, sizeof(header->Name));
    memcpy(item->version, header->Version, sizeof(header->Version));
    memcpy(item->path, node->path, sizeof(item->path));
    item->file_size = size;
    return true;
}

bool system_modules_read(system_modules_t *modules)
{
    Dmod_ModuleNode_t node = {0};
    if (!Dmod_OpenModules(&node))
        return false;

    system_modules_t found = {0};
    size_t capacity = 0;
    bool complete = true;
    Dmod_FileSize_t size = 0;
#if defined(DMOD_HAS_MODULE_STORAGE_SIZE)
    while (Dmod_ReadNextModuleWithSize(&node, &size))
#else
    while (Dmod_ReadNextModule(&node))
#endif
    {
        if (node.header.Name[0] != '\0' && !append_module(&found, &capacity, &node, size))
        {
            complete = false;
            break;
        }
    }
    Dmod_CloseModules(&node);
    Dmod_Free(modules->items);
    *modules = found;
    return complete;
}

bool system_storage_mount(const char *path)
{
    return strcmp(path, "/ext") == 0 || strncmp(path, "/mnt/", 5) == 0;
}
