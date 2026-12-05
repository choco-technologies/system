#ifndef SYSTEM_CPU_H
#define SYSTEM_CPU_H

/* Input is percent of a single core. A known topology scales it to total capacity. */
static inline unsigned system_cpu_capacity_percent(unsigned usage, unsigned cores)
{
    if (cores == 0)
        return usage;
    unsigned percent = usage / cores;
    if (usage % cores >= (cores / 2 + cores % 2))
        ++percent;
    return percent > 100 ? 100 : percent;
}

#endif
