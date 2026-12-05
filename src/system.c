#include "system_metrics.h"
#include "system_cpu.h"
#include "system_volume.h"
#include "dmheap.h"
#include "dmvfs.h"
#include "libdmview.h"
#include <errno.h>
#include <string.h>

#define DEFAULT_VIEW "/eviews/system/system.dmv"
#define DISPLAY_RETRY_MS 100
#define DISPLAY_WAIT_MS 10000
#define REFRESH_MS 1000
#define MODULE_PATH_LINES 9
#define MODULE_PATH_COLUMNS 32

typedef enum
{
    PAGE_OVERVIEW,
    PAGE_MEMORY,
    PAGE_DISKS,
    PAGE_MODULES,
    PAGE_INFO,
    PAGE_MODULE_DETAIL,
    PAGE_COUNT,
} page_t;

typedef struct
{
    uint32_t claim;
    page_t page;
    system_cpu_t cpu;
    unsigned cpu_cores;
    int32_t history[SYSTEM_GRAPH_SAMPLES];
    system_modules_t modules;
    size_t module_start;
    size_t selected_module;
    bool modules_complete;
    Dmod_Timestamp_t last_refresh;
} system_app_t;

static void put_int(const system_app_t* app, const char* property, int32_t value)
{
    (void)libdmview_prop_set_int(app->claim, property, value);
}

static void put_text(const system_app_t* app, const char* property, const char* value)
{
    (void)libdmview_prop_set_string(app->claim, property, value);
}

static void item_text(const system_app_t* app, const char* kind, size_t index, const char* field, const char* value)
{
    char property[32];
    Dmod_SnPrintf(property, sizeof(property), "%s%u.%s", kind, (unsigned)index, field);
    put_text(app, property, value);
}

static void item_int(const system_app_t* app, const char* kind, size_t index, const char* field, int32_t value)
{
    char property[32];
    Dmod_SnPrintf(property, sizeof(property), "%s%u.%s", kind, (unsigned)index, field);
    put_int(app, property, value);
}

static size_t storage_paths(char paths[SYSTEM_DISK_ROWS][DMOD_MAX_FILE_PATH_LENGTH])
{
    size_t count = 0;
#if defined(DMVFS_HAS_STATFS)
    for (int i = 0; i < dmvfs_get_max_mount_points() && count < SYSTEM_DISK_ROWS; ++i)
    {
        int result = dmvfs_get_mount_point(i, paths[count], sizeof(paths[count]));
        if (result == -ENOENT)
            break;
        if (result == 0 && system_storage_mount(paths[count]))
            ++count;
    }
#else
    /* Older SDKs enumerate media the same way as the PhoneUI launcher. */
    void* ext = Dmod_OpenDir("/ext");
    if (ext != NULL)
    {
        Dmod_CloseDir(ext);
        memcpy(paths[count++], "/ext", sizeof("/ext"));
    }
    void* media = Dmod_OpenDir("/mnt");
    if (media != NULL)
    {
        const Dmod_DirEntry_t* entry;
        while (count < SYSTEM_DISK_ROWS && (entry = Dmod_ReadDirEx(media)) != NULL)
        {
            if (entry->type != Dmod_DirEntryType_Dir ||
                strcmp(entry->name, ".") == 0 || strcmp(entry->name, "..") == 0)
                continue;
            int length = Dmod_SnPrintf(paths[count], sizeof(paths[count]), "/mnt/%s", entry->name);
            if (length > 0 && (size_t)length < sizeof(paths[count]))
                ++count;
        }
        Dmod_CloseDir(media);
    }
#endif
    return count;
}

static const char* find_view(char* path, size_t size)
{
    char paths[SYSTEM_DISK_ROWS][DMOD_MAX_FILE_PATH_LENGTH];
    size_t count = storage_paths(paths);
    for (size_t i = 0; i < count; ++i)
    {
        int length = Dmod_SnPrintf(path, size, "%s/views/system/system.dmv", paths[i]);
        if (length >= 0 && (size_t)length < size && Dmod_FileAvailable(path))
            return path;
    }
    return DEFAULT_VIEW;
}

static int claim_display(const char* display, const char* view, uint32_t* claim)
{
    int result = -ENODEV;
    for (int elapsed = 0; elapsed <= DISPLAY_WAIT_MS; elapsed += DISPLAY_RETRY_MS)
    {
        result = libdmview_claim(display, view, claim);
        if (result != -ENODEV)
            break;
        Dmod_ThreadSleep(DISPLAY_RETRY_MS);
    }
    return result;
}

static void format_bytes(char* out, size_t size, uint64_t bytes)
{
    const char* suffix = "B";
    uint64_t unit = 1;
    if (bytes >= 1024ULL * 1024 * 1024)
    {
        suffix = "GiB";
        unit = 1024ULL * 1024 * 1024;
    }
    else if (bytes >= 1024ULL * 1024)
    {
        suffix = "MiB";
        unit = 1024ULL * 1024;
    }
    else if (bytes >= 1024)
    {
        suffix = "KiB";
        unit = 1024;
    }

    if (unit == 1)
        Dmod_SnPrintf(out, size, "%llu %s", (unsigned long long)bytes, suffix);
    else
        Dmod_SnPrintf(out, size, "%llu.%u %s", (unsigned long long)(bytes / unit),
                     (unsigned)((bytes % unit) * 10 / unit), suffix);
}

static void publish_uptime(const system_app_t* app)
{
    uint64_t seconds = Dmod_GetUptime() / 1000;
    char text[48];
    Dmod_SnPrintf(text, sizeof(text), "%lluh %02um %02us", (unsigned long long)(seconds / 3600),
                 (unsigned)(seconds / 60 % 60), (unsigned)(seconds % 60));
    put_text(app, "uptime", text);
}

/* Zero means that this firmware does not publish its scheduler topology. */
static unsigned read_cpu_cores(void)
{
    const char* text = Dmod_GetEnv("DMBOOT_CPU_CORES");
    unsigned cores = 0;
    for (; text != NULL && *text != '\0'; ++text)
    {
        if (*text < '0' || *text > '9' || cores >= 64)
            return 0;
        cores = 10 * cores + (unsigned)(*text - '0');
    }
    return cores <= 64 ? cores : 0;
}

static void publish_cpu(system_app_t* app)
{
    int usage = system_cpu_update(&app->cpu);
    if (usage < 0)
    {
        put_text(app, "cpu.value", "—");
        return;
    }

    usage = (int)system_cpu_capacity_percent((unsigned)usage, app->cpu_cores);

    char value[24];
    Dmod_SnPrintf(value, sizeof(value), "%d%%", usage);
    put_text(app, "cpu.value", value);
    memmove(app->history, app->history + 1, (SYSTEM_GRAPH_SAMPLES - 1) * sizeof(app->history[0]));
    app->history[SYSTEM_GRAPH_SAMPLES - 1] = usage;
    for (size_t i = 0; i < SYSTEM_GRAPH_SAMPLES; ++i)
        item_int(app, "cpu", i, "value", app->history[i]);
}

static void publish_memory(const system_app_t* app, bool details)
{
    uint64_t used = 0, total = 0;
    size_t count = dmheap_get_default_context_count();
    size_t shown = 0;
    for (size_t i = 0; i < count; ++i)
    {
        dmheap_context_t* heap = dmheap_get_default_context_at(i);
        dmheap_stats_t stats;
        if (heap == NULL || !dmheap_get_stats(heap, &stats) || stats.heap_size == 0)
            continue;
        used += stats.heap_size - stats.free_bytes;
        total += stats.heap_size;
        if (!details || shown >= SYSTEM_HEAP_ROWS)
            continue;

        char space[24], capacity[24], free_block[24], value[64], fallback[24];
        format_bytes(space, sizeof(space), stats.free_bytes);
        format_bytes(capacity, sizeof(capacity), stats.heap_size);
        format_bytes(free_block, sizeof(free_block), stats.largest_free_block);
        const char* name = dmheap_get_context_name(heap);
        if (name == NULL || name[0] == '\0')
        {
            Dmod_SnPrintf(fallback, sizeof(fallback), "Pula %u", (unsigned)i + 1);
            name = fallback;
        }
        item_text(app, "mem", shown, "name", name);
        Dmod_SnPrintf(value, sizeof(value), "%s wolne z %s", space, capacity);
        item_text(app, "mem", shown, "value", value);
        Dmod_SnPrintf(value, sizeof(value), "Największy wolny blok  %s", free_block);
        item_text(app, "mem", shown, "detail", value);
        unsigned percent = (unsigned)(((uint64_t)stats.heap_size - stats.free_bytes) * 100 / stats.heap_size);
        Dmod_SnPrintf(value, sizeof(value), "%u%%", percent);
        item_text(app, "mem", shown, "percentText", value);
        item_int(app, "mem", shown, "percent", (int32_t)percent);
        item_int(app, "mem", shown, "on", 1);
        ++shown;
    }

    if (details)
    {
        for (size_t i = shown; i < SYSTEM_HEAP_ROWS; ++i)
            item_int(app, "mem", i, "on", 0);
        put_text(app, "mem.status", shown == 0 ? "Brak dostępnych statystyk pamięci" : "");
        return;
    }

    char taken[24], capacity[24], value[64];
    if (total == 0)
    {
        put_text(app, "mem.total", "Brak danych");
        return;
    }
    format_bytes(taken, sizeof(taken), used);
    format_bytes(capacity, sizeof(capacity), total);
    Dmod_SnPrintf(value, sizeof(value), "%s / %s", taken, capacity);
    put_text(app, "mem.total", value);
    put_int(app, "mem.percent", (int32_t)(used * 100 / total));
}

static void publish_disks(const system_app_t* app)
{
    char paths[SYSTEM_DISK_ROWS][DMOD_MAX_FILE_PATH_LENGTH];
    size_t count = storage_paths(paths);
    for (size_t shown = 0; shown < count; ++shown)
    {
        const char* path = paths[shown];
        item_text(app, "disk", shown, "name", path);
        item_int(app, "disk", shown, "on", 1);
        item_text(app, "disk", shown, "value", "Odczyt statystyk…");
        item_text(app, "disk", shown, "detail", "");

#if defined(DMVFS_HAS_STATFS)
        dmfsi_statfs_t stats;
        system_volume_usage_t usage;
        if (dmvfs_statfs(path, &stats) == 0 &&
            system_volume_usage(stats.block_count, stats.free_blocks, stats.block_size, &usage))
        {
            char free[24], total[24], used[24], text[64];
            format_bytes(free, sizeof(free), usage.free);
            format_bytes(total, sizeof(total), usage.total);
            Dmod_SnPrintf(text, sizeof(text), "%s wolne z %s", free, total);
            item_text(app, "disk", shown, "value", text);
            format_bytes(used, sizeof(used), usage.total - usage.free);
            Dmod_SnPrintf(text, sizeof(text), "%s zajęte (%u%%)  ·  blok %lu B", used, usage.percent,
                         (unsigned long)stats.block_size);
            item_text(app, "disk", shown, "detail", text);
        }
        else
#endif
            item_text(app, "disk", shown, "value", "Brak statystyk woluminu");
    }

    for (size_t i = count; i < SYSTEM_DISK_ROWS; ++i)
        item_int(app, "disk", i, "on", 0);
    put_text(app, "disk.status", count == 0 ? "Brak zamontowanych nośników" : "");
}

static void publish_modules(const system_app_t* app)
{
    char label[64];
    size_t end = app->module_start + SYSTEM_MODULE_ROWS;
    if (end > app->modules.count)
        end = app->modules.count;
    if (end > app->module_start)
        Dmod_SnPrintf(label, sizeof(label), "%u–%u z %u%s", (unsigned)(app->module_start + 1),
                     (unsigned)end, (unsigned)app->modules.count, app->modules_complete ? "" : "+");
    else
        Dmod_SnPrintf(label, sizeof(label), "%s", app->modules_complete ? "Brak modułów" : "Odczyt niekompletny");
    put_text(app, "module.range", label);
    put_int(app, "module.prev", app->module_start > 0);
    put_int(app, "module.next", end < app->modules.count);

    for (size_t i = 0; i < SYSTEM_MODULE_ROWS; ++i)
    {
        size_t index = app->module_start + i;
        if (index >= end)
        {
            item_int(app, "mod", i, "on", 0);
            continue;
        }
        const system_module_t* module = &app->modules.items[index];
        item_text(app, "mod", i, "name", module->name);
        bool loaded = Dmod_IsModuleLoaded(module->name);
        const char* state = loaded ? (Dmod_IsModuleUsed(module->name) ? "w użyciu" : "załadowany") : "dostępny";
        Dmod_SnPrintf(label, sizeof(label), "%s  ·  %s", module->version, state);
        item_text(app, "mod", i, "detail", label);
        item_int(app, "mod", i, "on", 1);
    }
}

typedef struct
{
    const char* module;
    size_t name_length;
    uint64_t bytes;
} module_heap_usage_t;

static void count_module_block(void* address, size_t size, const char* owner, void* context)
{
    (void)address;
    module_heap_usage_t* usage = context;
    if (owner == NULL || strncmp(owner, usage->module, usage->name_length) != 0)
        return;

    /* Loader tags hold either the module name or the name plus "#<instance>". */
    const char* suffix = owner + usage->name_length;
    if (*suffix == '#')
    {
        ++suffix;
        if (*suffix < '0' || *suffix > '9')
            return;
        while (*suffix >= '0' && *suffix <= '9')
            ++suffix;
    }
    if (*suffix == '\0')
        usage->bytes += size;
}

static void publish_module_runtime(const system_app_t* app)
{
    const system_module_t* module = &app->modules.items[app->selected_module];
    bool loaded = Dmod_IsModuleLoaded(module->name);
    put_text(app, "detail.loaded", loaded ? "Tak" : "Nie");
    put_text(app, "detail.busy", loaded && Dmod_IsModuleUsed(module->name) ? "Tak" : "Nie");

    module_heap_usage_t usage = { .module = module->name, .name_length = strlen(module->name) };
    size_t pools = dmheap_get_default_context_count();
    for (size_t i = 0; i < pools; ++i)
    {
        dmheap_context_t* heap = dmheap_get_default_context_at(i);
        if (heap != NULL)
            dmheap_for_each_used_block(heap, count_module_block, &usage);
    }
    char value[32];
    format_bytes(value, sizeof(value), usage.bytes);
    put_text(app, "detail.ram", pools != 0 ? value : "Brak danych");
}

static void publish_module_path(const system_app_t* app, const char* path)
{
    for (size_t i = 0; i < MODULE_PATH_LINES; ++i)
    {
        char line[MODULE_PATH_COLUMNS + 1];
        size_t length = 0;
        while (length < MODULE_PATH_COLUMNS && path[length] != '\0')
            ++length;
        if (length == MODULE_PATH_COLUMNS)
        {
            /* Keep UTF-8 characters intact across line boundaries. */
            while (length > 0 && ((unsigned char)path[length] & 0xC0) == 0x80)
                --length;
        }
        memcpy(line, path, length);
        line[length] = '\0';
        item_text(app, "path", i, "value", line);
        path += length;
    }
}

static void open_module(system_app_t* app, int32_t row)
{
    if (row < 0 || row >= SYSTEM_MODULE_ROWS ||
        app->module_start + (size_t)row >= app->modules.count)
        return;

    app->selected_module = app->module_start + (size_t)row;
    const system_module_t* module = &app->modules.items[app->selected_module];
    put_text(app, "detail.name", module->name);
    put_text(app, "detail.version", module->version);
    publish_module_path(app, module->path);
    Dmod_FileSize_t size = module->file_size;
    Dmod_FileStat_t stat;
    if (size == 0 && module->path[0] != '[' && Dmod_FileStat(module->path, &stat) == 0)
        size = stat.Size;
    char value[32];
    format_bytes(value, sizeof(value), size);
    put_text(app, "detail.file", size != 0 ? value : "Brak danych");
    publish_module_runtime(app);
    app->page = PAGE_MODULE_DETAIL;
    app->last_refresh = Dmod_GetUptime();
    put_int(app, "page", PAGE_MODULE_DETAIL);
}

static void close_module(system_app_t* app)
{
    app->page = PAGE_MODULES;
    put_int(app, "page", PAGE_MODULES);
    publish_modules(app);
}

static void put_env(const system_app_t* app, const char* property, const char* name)
{
    const char* value = Dmod_GetEnv(name);
    put_text(app, property, value != NULL && value[0] != '\0' ? value : "Brak danych");
}

static void select_page(system_app_t* app, page_t page)
{
    if (app->page == PAGE_OVERVIEW && page != PAGE_OVERVIEW)
    {
        Dmod_Free(app->cpu.previous);
        app->cpu = (system_cpu_t){0};
    }
    app->page = page;
    app->last_refresh = Dmod_GetUptime();
    put_int(app, "page", page);
    switch (page)
    {
        case PAGE_OVERVIEW:
        {
            char scope[64];
            if (app->cpu_cores > 0)
                Dmod_SnPrintf(scope, sizeof(scope), "Aktywne rdzenie: %u  ·  obciążenie łączne", app->cpu_cores);
            put_text(app, "cpu.scope", app->cpu_cores > 0 ? scope : "100% odpowiada jednemu zajętemu rdzeniowi");
            publish_cpu(app);
            publish_memory(app, false);
            publish_uptime(app);
            break;
        }
        case PAGE_MEMORY:
            publish_memory(app, true);
            break;
        case PAGE_DISKS:
            publish_disks(app);
            break;
        case PAGE_MODULES:
            put_text(app, "module.range", "Odczyt modułów…");
            app->modules_complete = system_modules_read(&app->modules);
            app->module_start = 0;
            put_int(app, "module.start", 0);
            publish_modules(app);
            break;
        case PAGE_INFO:
            put_env(app, "info.board", "DMBOOT_BOARD");
            put_env(app, "info.mcu", "DMBOOT_MCU_NAME");
            put_env(app, "info.build", "DMBOOT_BUILD_ID");
            put_env(app, "info.dmod", "DMOD_VERSION");
            put_text(app, "info.app", SYSTEM_APP_VERSION);
            publish_uptime(app);
            break;
        case PAGE_MODULE_DETAIL:
        case PAGE_COUNT:
            break;
    }
}

static void handle_event(system_app_t* app, const libdmview_event_t* event)
{
    if (strcmp(event->name, "tab") == 0 && event->value >= 0 && event->value < PAGE_MODULE_DETAIL)
    {
        if (app->page == PAGE_MODULE_DETAIL && event->value == PAGE_MODULES)
            close_module(app);
        else
            select_page(app, (page_t)event->value);
    }
    else if (app->page == PAGE_MODULES && strcmp(event->name, "module.open") == 0)
        open_module(app, event->value);
    else if (app->page == PAGE_MODULE_DETAIL && strcmp(event->name, "module.back") == 0)
        close_module(app);
    else if (app->page == PAGE_DISKS && strcmp(event->name, "disk.refresh") == 0)
        publish_disks(app);
    else if (app->page == PAGE_MODULES && strcmp(event->name, "module.page") == 0)
    {
        if (event->value > 0 && app->module_start + SYSTEM_MODULE_ROWS < app->modules.count)
            app->module_start += SYSTEM_MODULE_ROWS;
        else if (event->value < 0 && app->module_start > 0)
            app->module_start -= SYSTEM_MODULE_ROWS;
        else
            return;
        put_int(app, "module.start", (int32_t)app->module_start);
        publish_modules(app);
    }
}

int main(int argc, char* argv[])
{
    const char* display = NULL;
    const char* view = NULL;
    page_t initial_page = PAGE_OVERVIEW;
    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--display") == 0 && i + 1 < argc)
            display = argv[++i];
        else if (strcmp(argv[i], "--open") == 0 && i + 1 < argc)
        {
            const char* page = argv[++i];
            if (page[0] == '4' && page[1] == '\0')
                initial_page = PAGE_INFO;
        }
        else
            view = argv[i];
    }

    char path[DMOD_MAX_FILE_PATH_LENGTH];
    if (view == NULL)
        view = find_view(path, sizeof(path));
    system_app_t app = { .cpu_cores = read_cpu_cores() };
    int result = claim_display(display, view, &app.claim);
    if (result != 0)
    {
        DMOD_LOG_ERROR("system: cannot claim %s with %s (%d)\n", display != NULL ? display : "display", view, result);
        return result;
    }
    DMOD_LOG_INFO("system: showing %s on %s\n", view, display != NULL ? display : "display");
    select_page(&app, initial_page);

    libdmview_event_t event;
    while ((result = libdmview_wait_event(app.claim, &event, 250)) != -ENOENT)
    {
        if (result == 0)
            handle_event(&app, &event);
        else if (result != -ETIMEDOUT && result != -EAGAIN)
            break;

        Dmod_Timestamp_t now = Dmod_GetUptime();
        if (now - app.last_refresh < REFRESH_MS)
            continue;
        app.last_refresh = now;
        if (app.page == PAGE_OVERVIEW)
        {
            publish_cpu(&app);
            publish_memory(&app, false);
            publish_uptime(&app);
        }
        else if (app.page == PAGE_MEMORY)
            publish_memory(&app, true);
        else if (app.page == PAGE_INFO)
            publish_uptime(&app);
        else if (app.page == PAGE_MODULE_DETAIL)
            publish_module_runtime(&app);
    }

    Dmod_Free(app.cpu.previous);
    Dmod_Free(app.modules.items);
    (void)libdmview_release(app.claim);
    return result == -ENOENT ? 0 : result;
}
