/* Sample helpers: half floats, a minimal PNG writer (uncompressed deflate, no dependencies) and the scores the
   samples print. C99. */
#ifndef MLDN_SAMPLE_IMAGE_OUT_H
#define MLDN_SAMPLE_IMAGE_OUT_H

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static float half_to_float(uint16_t h)
{
    const uint32_t sign = (uint32_t)(h >> 15) << 31;
    uint32_t exp = (h >> 10) & 0x1F, man = h & 0x3FF, bits;
    float f;
    if (exp == 0)
    {
        if (man == 0)
            bits = sign;
        else
        {
            exp = 127 - 15 + 1;
            while (!(man & 0x400))
            {
                man <<= 1;
                --exp;
            }
            man &= 0x3FF;
            bits = sign | (exp << 23) | (man << 13);
        }
    }
    else if (exp == 31)
        bits = sign | 0x7F800000u | (man << 13);
    else
        bits = sign | ((exp - 15 + 127) << 23) | (man << 13);
    memcpy(&f, &bits, 4);
    return f;
}

/* ---- PNG: 8-bit RGB, stored (uncompressed) deflate blocks. */
static uint32_t png_crc(const uint8_t* p, size_t n, uint32_t c)
{
    static uint32_t table[256];
    static int ready = 0;
    size_t i;
    if (!ready)
    {
        uint32_t k, v;
        for (k = 0; k < 256; ++k)
        {
            v = k;
            for (i = 0; i < 8; ++i)
                v = (v & 1) ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            table[k] = v;
        }
        ready = 1;
    }
    c = ~c;
    for (i = 0; i < n; ++i)
        c = table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return ~c;
}

static void png_be32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v;
}

static void png_chunk(FILE* f, const char* type, const uint8_t* data, uint32_t n)
{
    uint8_t head[8];
    uint8_t tail[4];
    uint32_t c;
    png_be32(head, n);
    memcpy(head + 4, type, 4);
    fwrite(head, 1, 8, f);
    if (n)
        fwrite(data, 1, n, f);
    c = png_crc(head + 4, 4, 0);
    c = png_crc(data, n, c);
    png_be32(tail, c);
    fwrite(tail, 1, 4, f);
}

/* rgb: width x height x 3 bytes. 0 on success. */
static int png_write(const char* path, const uint8_t* rgb, uint32_t width, uint32_t height)
{
    const size_t row = (size_t)width * 3 + 1, raw = row * height;
    const size_t blocks = (raw + 65534) / 65535;
    uint8_t* z = (uint8_t*)malloc(2 + raw + blocks * 5 + 4);
    uint8_t* filtered = (uint8_t*)malloc(raw);
    uint8_t ihdr[13];
    uint32_t a = 1, b = 0, y;
    size_t i, o = 0, done = 0;
    FILE* f = fopen(path, "wb");
    if (!f || !z || !filtered)
    {
        if (f)
            fclose(f);
        free(z);
        free(filtered);
        return 1;
    }
    for (y = 0; y < height; ++y)
    {
        filtered[y * row] = 0;   /* filter: none */
        memcpy(filtered + y * row + 1, rgb + (size_t)y * width * 3, (size_t)width * 3);
    }
    z[o++] = 0x78, z[o++] = 0x01;
    while (done < raw)
    {
        const size_t n = raw - done < 65535 ? raw - done : 65535;
        z[o++] = done + n == raw ? 1 : 0;
        z[o++] = (uint8_t)n, z[o++] = (uint8_t)(n >> 8);
        z[o++] = (uint8_t)~n, z[o++] = (uint8_t)(~n >> 8);
        memcpy(z + o, filtered + done, n);
        o += n;
        done += n;
    }
    for (i = 0; i < raw; ++i)
    {
        a = (a + filtered[i]) % 65521;
        b = (b + a) % 65521;
    }
    png_be32(z + o, (b << 16) | a);
    o += 4;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    png_be32(ihdr, width);
    png_be32(ihdr + 4, height);
    ihdr[8] = 8, ihdr[9] = 2, ihdr[10] = 0, ihdr[11] = 0, ihdr[12] = 0;   /* 8-bit RGB */
    png_chunk(f, "IHDR", ihdr, 13);
    png_chunk(f, "IDAT", z, (uint32_t)o);
    png_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(z);
    free(filtered);
    return 0;
}

/* Linear HDR RGB (float x 3) into 8-bit display RGB: x / (1 + x), then sRGB-ish gamma. */
static void tonemap_rgb(const float* in, uint8_t* out, size_t pixels, float scale)
{
    size_t i;
    for (i = 0; i < pixels * 3; ++i)
    {
        float v = in[i] * scale;
        v = v > 0.0f ? v / (1.0f + v) : 0.0f;
        out[i] = (uint8_t)(powf(v, 1.0f / 2.2f) * 255.0f + 0.5f);
    }
}

/* ||a - b|| / ||b|| over RGB. */
static double rel_l2(const float* a, const float* b, size_t pixels)
{
    double num = 0.0, den = 0.0;
    size_t i;
    for (i = 0; i < pixels * 3; ++i)
    {
        const double d = (double)a[i] - b[i];
        num += d * d;
        den += (double)b[i] * b[i];
    }
    return den > 0.0 ? sqrt(num / den) : 0.0;
}

#endif
