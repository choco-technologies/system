#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "../src/system_volume.h"
#include "../src/system_cpu.h"

DMOD_TEST_STEP(reports_capacity_and_usage_above_four_gibibytes)
{
    system_volume_usage_t usage = {0};
    DMOD_TEST_EXPECT_TRUE(system_volume_usage(2097152, 1048576, 4096, &usage));
    DMOD_TEST_EXPECT_TRUE(usage.total == 8589934592ULL);
    DMOD_TEST_EXPECT_TRUE(usage.free == 4294967296ULL);
    DMOD_TEST_EXPECT_EQ(usage.percent, 50);
}

DMOD_TEST_STEP(rejects_invalid_or_overflowing_volume_geometry)
{
    system_volume_usage_t usage = {0};
    DMOD_TEST_EXPECT_FALSE(system_volume_usage(100, 101, 4096, &usage));
    DMOD_TEST_EXPECT_FALSE(system_volume_usage(100, 0, 0, &usage));
    DMOD_TEST_EXPECT_FALSE(system_volume_usage(UINT64_MAX, 0, 4096, &usage));
}

DMOD_TEST_STEP(scales_cpu_samples_to_the_available_capacity)
{
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(100, 1), 100);
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(100, 2), 50);
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(151, 2), 76);
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(200, 2), 100);
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(210, 2), 100);
    DMOD_TEST_EXPECT_EQ(system_cpu_capacity_percent(115, 0), 115);
}
