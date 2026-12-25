#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/psxgpu.h"
#include "backend/psxgpu_hd.h"
#include "host/overlay.h"
#include "host/shot.h"
#include "host/theatre/skin.h"

/* Minimal zero-dependency RGB PNG writer (stored deflate blocks) for headless verification. */

static uint32_t g_crc[256];
static int g_crc_ready;

static void crc_init(void) {
    uint32_t n, k, c;
    if (g_crc_ready) {
        return;
    }
    for (n = 0; n < 256; n++) {
        c = n;
        for (k = 0; k < 8; k++) {
            c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        g_crc[n] = c;
    }
    g_crc_ready = 1;
}

static uint32_t crc_update(uint32_t c, const uint8_t *buf, size_t len) {
    c ^= 0xFFFFFFFFu;
    while (len--) {
        c = g_crc[(c ^ *buf++) & 0xFFu] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

static uint32_t adler32_calc(const uint8_t *buf, size_t len) {
    uint32_t a = 1, b = 0;
    size_t i;
    for (i = 0; i < len; i++) {
        a = (a + buf[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void write_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len) {
    uint8_t hdr[4];
    uint32_t c;
    put_be32(hdr, len);
    fwrite(hdr, 1, 4, f);
    fwrite(type, 1, 4, f);
    if (len > 0) {
        fwrite(data, 1, len, f);
    }
    c = crc_update(crc_update(0, (const uint8_t *)type, 4), data, len);
    put_be32(hdr, c);
    fwrite(hdr, 1, 4, f);
}

int Host_WritePng(const char *path, const uint8_t *rgb, int w, int h) {
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    size_t row_bytes = (size_t)w * 3u;
    size_t raw_size = (row_bytes + 1u) * (size_t)h;
    size_t max_blocks = (raw_size + 65534u) / 65535u;
    size_t zcap = 2u + raw_size + max_blocks * 5u + 4u;
    uint8_t *raw = (uint8_t *)malloc(raw_size);
    uint8_t *zbuf = (uint8_t *)malloc(zcap);
    uint8_t ihdr[13];
    size_t pos = 0, off = 0;
    int y;
    FILE *f;

    if (!raw || !zbuf) {
        free(raw);
        free(zbuf);
        return -1;
    }
    crc_init();
    for (y = 0; y < h; y++) {
        raw[(size_t)y * (row_bytes + 1u)] = 0;
        memcpy(raw + (size_t)y * (row_bytes + 1u) + 1u, rgb + (size_t)y * row_bytes, row_bytes);
    }
    zbuf[pos++] = 0x78;
    zbuf[pos++] = 0x01;
    while (off < raw_size) {
        size_t chunk = raw_size - off;
        uint8_t last = 0;
        if (chunk > 65535u) {
            chunk = 65535u;
        } else {
            last = 1;
        }
        zbuf[pos++] = last;
        zbuf[pos++] = (uint8_t)(chunk & 0xFFu);
        zbuf[pos++] = (uint8_t)((chunk >> 8) & 0xFFu);
        zbuf[pos++] = (uint8_t)((~chunk) & 0xFFu);
        zbuf[pos++] = (uint8_t)(((~chunk) >> 8) & 0xFFu);
        memcpy(zbuf + pos, raw + off, chunk);
        pos += chunk;
        off += chunk;
    }
    put_be32(zbuf + pos, adler32_calc(raw, raw_size));
    pos += 4u;

    f = fopen(path, "wb");
    if (!f) {
        free(raw);
        free(zbuf);
        return -1;
    }
    fwrite(sig, 1, 8, f);
    put_be32(ihdr, (uint32_t)w);
    put_be32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8;
    ihdr[9] = 2; /* RGB */
    ihdr[10] = 0;
    ihdr[11] = 0;
    ihdr[12] = 0;
    write_chunk(f, "IHDR", ihdr, 13);
    write_chunk(f, "IDAT", zbuf, (uint32_t)pos);
    write_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw);
    free(zbuf);
    return 0;
}

static uint8_t c5_to_8(uint16_t v) {
    return (uint8_t)((v << 3) | (v >> 2));
}

void Host_SaveShot(const char *dir, const char *tag) {
    static uint32_t disp_px_1x[640 * 480];
    uint32_t *disp_px = NULL;
    uint32_t *disp_alloc = NULL;
    uint8_t *rgb;
    char path[1024];
    int w = 0, h = 0, ok = 0, i, x, y;

    if (!dir || !tag) {
        return;
    }
    if (PsxHd_On() && PsxGpu_ReadDisplayHd(NULL, &w, &h) && w > 0 && h > 0) {
        disp_alloc = (uint32_t *)malloc((size_t)w * (size_t)h * sizeof(uint32_t));
        if (disp_alloc && PsxGpu_ReadDisplayHd(disp_alloc, &w, &h) && w > 0 && h > 0) {
            disp_px = disp_alloc;
            ok = 1;
        }
    }
    if (!ok) {
        if (PsxGpu_ReadDisplay(disp_px_1x, &w, &h) && w > 0 && h > 0) {
            disp_px = disp_px_1x;
            ok = 1;
        }
    }
    if (ok && disp_px) {
        uint32_t *large = TheatreSkin_Enlarge(disp_px, &w, &h);
        if (large) {
            disp_px = large;
        }
        Host_OverlayComposite(disp_px, w, h);
        rgb = (uint8_t *)malloc((size_t)w * (size_t)h * 3u);
        if (rgb) {
            for (i = 0; i < w * h; i++) {
                uint32_t p = disp_px[i];
                rgb[i * 3 + 0] = (uint8_t)((p >> 16) & 0xFFu);
                rgb[i * 3 + 1] = (uint8_t)((p >> 8) & 0xFFu);
                rgb[i * 3 + 2] = (uint8_t)(p & 0xFFu);
            }
            snprintf(path, sizeof(path), "%s/%s_display.png", dir, tag);
            if (Host_WritePng(path, rgb, w, h) == 0) {
                printf("[shot] saved %s (%dx%d)\n", path, w, h);
            }
            free(rgb);
        }
    } else {
        printf("[shot] %s: display off (skipped display PNG)\n", tag);
    }
    free(disp_alloc);

    rgb = (uint8_t *)malloc((size_t)PSXGPU_VRAM_W * (size_t)PSXGPU_VRAM_H * 3u);
    if (rgb) {
        for (y = 0; y < PSXGPU_VRAM_H; y++) {
            for (x = 0; x < PSXGPU_VRAM_W; x++) {
                uint16_t px = PsxGpu_Vram[y][x];
                size_t idx = ((size_t)y * PSXGPU_VRAM_W + (size_t)x) * 3u;
                rgb[idx + 0] = c5_to_8(px & 0x1Fu);
                rgb[idx + 1] = c5_to_8((px >> 5) & 0x1Fu);
                rgb[idx + 2] = c5_to_8((px >> 10) & 0x1Fu);
            }
        }
        snprintf(path, sizeof(path), "%s/%s_vram.png", dir, tag);
        if (Host_WritePng(path, rgb, PSXGPU_VRAM_W, PSXGPU_VRAM_H) == 0) {
            printf("[shot] saved %s (%dx%d)\n", path, PSXGPU_VRAM_W, PSXGPU_VRAM_H);
        }
        free(rgb);
    }
    fflush(stdout);
}
