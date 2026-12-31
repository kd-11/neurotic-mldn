/* The samples' --profile (C99): each frame's GPU timestamps from the SDK's profiler (MlDnD3D12Profiler /
   MlDnVkProfiler) and its stage names (mldnGetProfileStages); the report is each stage's median over the frames after
   the first few (pipeline and FSR context creation, the history reset), the sum of the medians, and the median of
   the frame totals. Frames whose stage list differs from the first measured one are left out and counted. */
#ifndef MLDN_SAMPLE_PROFILE_H
#define MLDN_SAMPLE_PROFILE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nr_mldn.h"

#define PROFILE_QUERIES 512
#define PROFILE_MAX_FRAMES 256
#define PROFILE_SKIP 3

typedef struct Profile
{
    uint32_t stageCount, frames, skipped, mismatched;
    char names[PROFILE_QUERIES][80];
    double ms[PROFILE_QUERIES][PROFILE_MAX_FRAMES];
    double total[PROFILE_MAX_FRAMES];
} Profile;

static int profile_cmp(const void* a, const void* b)
{
    const double x = *(const double*)a, y = *(const double*)b;
    return x < y ? -1 : x > y;
}

static double profile_median(const double* v, uint32_t n)
{
    double* s;
    double m;
    if (!n)
        return 0.0;
    s = (double*)malloc(sizeof(double) * n);
    memcpy(s, v, sizeof(double) * n);
    qsort(s, n, sizeof(double), profile_cmp);
    m = n % 2 ? s[n / 2] : 0.5 * (s[n / 2 - 1] + s[n / 2]);
    free(s);
    return m;
}

/* One frame: ticks[0..count] as the GPU wrote them, ticksPerMs from the queue / device. */
static void profile_add(Profile* p, MlDnContext context, const uint64_t* ticks, double ticksPerMs)
{
    const char* names[PROFILE_QUERIES];
    uint32_t count = PROFILE_QUERIES - 1, i;
    if (mldnGetProfileStages(context, &count, names) < MLDN_SUCCESS || count == 0)
        return;
    if (p->skipped < PROFILE_SKIP)
    {
        ++p->skipped;
        return;
    }
    if (p->frames == 0)
    {
        p->stageCount = count;
        for (i = 0; i < count; ++i)
        {
            strncpy(p->names[i], names[i], sizeof(p->names[i]) - 1);
            p->names[i][sizeof(p->names[i]) - 1] = 0;
        }
    }
    else
    {
        int same = count == p->stageCount;
        for (i = 0; same && i < count; ++i)
            same = !strncmp(p->names[i], names[i], sizeof(p->names[i]) - 1);
        if (!same)
        {
            ++p->mismatched;
            return;
        }
    }
    if (p->frames >= PROFILE_MAX_FRAMES)
        return;
    for (i = 0; i < count; ++i)
        p->ms[i][p->frames] = (double)(ticks[i + 1] - ticks[i]) / ticksPerMs;
    p->total[p->frames] = (double)(ticks[count] - ticks[0]) / ticksPerMs;
    ++p->frames;
}

static void profile_print(const Profile* p, const char* api)
{
    uint32_t i;
    double sum = 0.0;
    if (!p->frames)
    {
        printf("profile: no frames measured\n");
        return;
    }
    printf("profile (%s): median of %u frames (first %u skipped%s)\n", api, p->frames, PROFILE_SKIP,
           p->mismatched ? ", some with another stage list left out" : "");
    for (i = 0; i < p->stageCount; ++i)
    {
        const double m = profile_median(p->ms[i], p->frames);
        sum += m;
        printf("  %8.3f ms  %s\n", m, p->names[i]);
    }
    printf("  %8.3f ms  sum of stage medians; median frame %.3f ms\n", sum, profile_median(p->total, p->frames));
}

#endif
