/* MLDN minimal samples: the --model argument as an MlDnModelSelector.

       default            the default model (the newest stable model of the newest family)
       perf | quality     the automatic choice preferring performance / quality (MLDN_MODEL_AUTO_PREFER_*)
       F                  family F's newest stable version, e.g. 10
       M.m.p              an exact version, e.g. 7.5.0 (family 7 = the major)

   Returns 0 on success. */
#pragma once

#include <stdio.h>
#include <string.h>

#include "nr_mldn.h"

static int model_arg_parse(const char* s, MlDnModelSelector* out)
{
    unsigned a = 0, b = 0, c = 0;
    out->family = 0;
    out->version = MLDN_MODEL_AUTO_DEFAULT;
    if (!strcmp(s, "default"))
        return 0;
    if (!strcmp(s, "perf") || !strcmp(s, "performance"))
    {
        out->version = MLDN_MODEL_AUTO_PREFER_PERFORMANCE;
        return 0;
    }
    if (!strcmp(s, "quality"))
    {
        out->version = MLDN_MODEL_AUTO_PREFER_QUALITY;
        return 0;
    }
    if (sscanf(s, "%u.%u.%u", &a, &b, &c) == 3)
    {
        out->family = a;
        out->version = MLDN_MAKE_VERSION(a, b, c);
        return 0;
    }
    if (sscanf(s, "%u", &a) == 1 && a > 0)
    {
        out->family = a;
        return 0;
    }
    printf("--model %s: expected default, perf, quality, a family (10) or a version (7.5.0)\n", s);
    return 1;
}
