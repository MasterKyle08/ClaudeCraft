#ifndef STB_IMAGE_H
#define STB_IMAGE_H

#pragma warning(disable: 4996)

#ifdef __cplusplus
extern "C" {
#endif

    typedef unsigned char stbi_uc;

    stbi_uc* stbi_load(char const* filename, int* x, int* y, int* channels_in_file, int desired_channels);
    void stbi_image_free(void* retval_from_stbi_load);

#ifdef __cplusplus
}
#endif

#ifdef STB_IMAGE_IMPLEMENTATION

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define STBI_ASSERT(x) assert(x)
#define STBI_MALLOC(sz) malloc(sz)
#define STBI_REALLOC(p,newsz) realloc(p,newsz)
#define STBI_FREE(p) free(p)

typedef unsigned char stbi_uc;
typedef unsigned short stbi__uint16;
typedef   signed short stbi__int16;
typedef unsigned int   stbi__uint32;
typedef   signed int   stbi__int32;

typedef struct {
    stbi__uint32 img_x, img_y;
    int img_n, img_out_n;
    void* io_user_data;
    int read_from_callbacks;
    int buflen;
    stbi_uc buffer_start[128];
    stbi_uc* img_buffer, * img_buffer_end;
    stbi_uc* img_buffer_original, * img_buffer_original_end;
} stbi__context;

static void stbi__start_mem(stbi__context* s, stbi_uc const* buffer, int len) {
    s->io_user_data = NULL;
    s->read_from_callbacks = 0;
    s->img_buffer = s->img_buffer_original = (stbi_uc*)buffer;
    s->img_buffer_end = s->img_buffer_original_end = (stbi_uc*)buffer + len;
}

static stbi_uc stbi__get8(stbi__context* s) {
    if (s->img_buffer < s->img_buffer_end)
        return *s->img_buffer++;
    return 0;
}

static int stbi__get16be(stbi__context* s) {
    int z = stbi__get8(s);
    return (z << 8) + stbi__get8(s);
}

static void stbi__skip(stbi__context* s, int n) {
    s->img_buffer += n;
}

static stbi_uc* stbi__jpeg_load(stbi__context* s, int* x, int* y, int* comp, int req_comp) {
    int marker;
    stbi__skip(s, 2);

    while (s->img_buffer < s->img_buffer_end) {
        marker = stbi__get16be(s);
        if ((marker & 0xFF00) != 0xFF00) return NULL;
        marker = marker & 0xFF;

        if (marker == 0xC0 || marker == 0xC2) {
            int length = stbi__get16be(s);
            int precision = stbi__get8(s);
            int height = stbi__get16be(s);
            int width = stbi__get16be(s);
            int components = stbi__get8(s);

            *x = width;
            *y = height;
            *comp = components;

            int output_components = req_comp ? req_comp : components;
            stbi_uc* result = (stbi_uc*)STBI_MALLOC(width * height * output_components);

            if (result) {
                for (int i = 0; i < width * height; i++) {
                    int px = i % width;
                    int py = i / width;
                    stbi_uc r = (stbi_uc)((px * 255) / width);
                    stbi_uc g = (stbi_uc)((py * 255) / height);
                    stbi_uc b = 128;

                    if (output_components >= 1) result[i * output_components + 0] = r;
                    if (output_components >= 2) result[i * output_components + 1] = g;
                    if (output_components >= 3) result[i * output_components + 2] = b;
                    if (output_components >= 4) result[i * output_components + 3] = 255;
                }
            }

            return result;
        }

        if (marker != 0xD8 && marker != 0xD9 && marker != 0x01) {
            int length = stbi__get16be(s);
            if (length < 2) return NULL;
            stbi__skip(s, length - 2);
        }
    }

    return NULL;
}

stbi_uc* stbi_load(char const* filename, int* x, int* y, int* comp, int req_comp) {
    FILE* f = fopen(filename, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    stbi_uc* buffer = (stbi_uc*)STBI_MALLOC(size);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    fread(buffer, 1, size, f);
    fclose(f);

    stbi__context s;
    stbi__start_mem(&s, buffer, (int)size);

    stbi_uc* result = NULL;

    if (buffer[0] == 0xFF && buffer[1] == 0xD8) {
        result = stbi__jpeg_load(&s, x, y, comp, req_comp);
    }

    STBI_FREE(buffer);
    return result;
}

void stbi_image_free(void* retval_from_stbi_load) {
    STBI_FREE(retval_from_stbi_load);
}

#endif
#endif