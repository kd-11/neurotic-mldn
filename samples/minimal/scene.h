/* The demo scene the samples run: a short pre-rendered sequence (".mldnscene") with every input a game passes to
   MLDN, per frame, plus a converged reference image to score the output against.

   Format (little-endian), version 1:
       char magic[8] = "MLDNSCN1"; uint32 version, width, height, frameCount, planeCount;
       planeCount x { char name[24]; uint32 inputId (MlDnInputId, 0 = not an input); uint32 dxgiFormat;
                      uint32 bytesPerPixel; }
       frameCount x { float jitter[2]; float worldToView[16]; float viewToClip[16]; each plane's pixels in table
                      order, rows tightly packed }

   Conventions of the shipped scene: world-space normals, hardware depth (reversed Z, infinite far plane), motion in
   pixels from the current to the previous position, row-major matrices with row vectors (view = world * worldToView,
   clip = view * viewToClip, +z forward). C99, no dependencies. */
#ifndef MLDN_SAMPLE_SCENE_H
#define MLDN_SAMPLE_SCENE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCENE_MAX_PLANES 16

typedef struct ScenePlane
{
    char name[24];
    uint32_t inputId;      /* MlDnInputId; 0 = the reference */
    uint32_t dxgiFormat;
    uint32_t bytesPerPixel;
} ScenePlane;

typedef struct SceneFrame
{
    float jitter[2];
    float worldToView[16];
    float viewToClip[16];
    const uint8_t* pixels[SCENE_MAX_PLANES];   /* into Scene.data */
} SceneFrame;

typedef struct Scene
{
    uint32_t width, height, frameCount, planeCount;
    ScenePlane planes[SCENE_MAX_PLANES];
    SceneFrame* frames;
    uint8_t* data;
} Scene;

static uint32_t scene_u32(const uint8_t* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void scene_free(Scene* s)
{
    free(s->frames);
    free(s->data);
    memset(s, 0, sizeof(*s));
}

/* 0 on success; prints why not otherwise. */
static int scene_load(Scene* s, const char* path)
{
    FILE* f = NULL;
    long size;
    size_t off, t, k;
    memset(s, 0, sizeof(*s));
    f = fopen(path, "rb");
    if (!f)
    {
        printf("cannot open the scene %s\n", path);
        return 1;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    s->data = size > 28 ? (uint8_t*)malloc((size_t)size) : NULL;
    if (!s->data || fread(s->data, 1, (size_t)size, f) != (size_t)size)
    {
        fclose(f);
        scene_free(s);
        printf("cannot read the scene %s\n", path);
        return 1;
    }
    fclose(f);
    if (memcmp(s->data, "MLDNSCN1", 8) != 0 || scene_u32(s->data + 8) != 1)
    {
        scene_free(s);
        printf("%s is not a version 1 scene\n", path);
        return 1;
    }
    s->width = scene_u32(s->data + 12);
    s->height = scene_u32(s->data + 16);
    s->frameCount = scene_u32(s->data + 20);
    s->planeCount = scene_u32(s->data + 24);
    off = 28;
    if (s->planeCount > SCENE_MAX_PLANES)
    {
        scene_free(s);
        printf("%s: too many planes\n", path);
        return 1;
    }
    for (k = 0; k < s->planeCount; ++k, off += 36)
    {
        memcpy(s->planes[k].name, s->data + off, 24);
        s->planes[k].name[23] = 0;
        s->planes[k].inputId = scene_u32(s->data + off + 24);
        s->planes[k].dxgiFormat = scene_u32(s->data + off + 28);
        s->planes[k].bytesPerPixel = scene_u32(s->data + off + 32);
    }
    s->frames = (SceneFrame*)calloc(s->frameCount, sizeof(SceneFrame));
    for (t = 0; t < s->frameCount; ++t)
    {
        SceneFrame* fr = &s->frames[t];
        memcpy(fr->jitter, s->data + off, 8);
        memcpy(fr->worldToView, s->data + off + 8, 64);
        memcpy(fr->viewToClip, s->data + off + 72, 64);
        off += 136;
        for (k = 0; k < s->planeCount; ++k)
        {
            fr->pixels[k] = s->data + off;
            off += (size_t)s->width * s->height * s->planes[k].bytesPerPixel;
        }
    }
    if (off != (size_t)size)
    {
        scene_free(s);
        printf("%s: truncated or malformed\n", path);
        return 1;
    }
    return 0;
}

/* The plane carrying `inputId` (0 = the reference), or -1. */
static int scene_plane(const Scene* s, uint32_t inputId)
{
    uint32_t k;
    for (k = 0; k < s->planeCount; ++k)
        if (s->planes[k].inputId == inputId)
            return (int)k;
    return -1;
}

#endif
