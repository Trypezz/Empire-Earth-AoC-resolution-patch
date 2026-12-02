/*
 * Empire Earth: The Art of Conquest resolution patch
 * Copyright (C) 2026-2027 Trypezz
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/*   Compilation:
 *
 *   (Linux Binary)
 *   gcc -O2 -o ee-resolution-patch ee-resolution-patch.c
 *
 *   (Windows Exe Binary)
 *   x86_64-w64-mingw32-gcc -O2 -static -o ee-resolution-patch.exe
 * ee-resolution-patch.c
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <limits.h>
#include <unistd.h>
#endif

#define EXE_BASE 0x400000
#define DDRAW_BASE 0x18000000
#define EXE_CAVE 0x436E00
#define DDRAW_CAVE 0x6B30
#define EXE_SIZE 6278504
#define DDRAW_SIZE 1658880
#define EXE_CAVE_LEN 21
#define DLL_CAVE_LEN 41
#define MAX_PATCH 48
#define MAX_SITES 40

typedef struct {
  int off;
  const uint8_t *original;
  uint8_t patched[MAX_PATCH];
  int len;
  const char *label;
} Site;

static char errbuf[512];
static uint8_t cc_pad[DLL_CAVE_LEN];
static int cc_ready;

static int failf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(errbuf, sizeof errbuf, fmt, ap);
  va_end(ap);
  return -1;
}

static void put_u32(uint8_t *p, uint32_t n) {
  p[0] = (uint8_t)(n & 0xff);
  p[1] = (uint8_t)((n >> 8) & 0xff);
  p[2] = (uint8_t)((n >> 16) & 0xff);
  p[3] = (uint8_t)((n >> 24) & 0xff);
}

static void put_f32(uint8_t *p, int n) {
  float f = (float)n;
  uint32_t bits;
  memcpy(&bits, &f, 4);
  put_u32(p, bits);
}

static void put_rel32(uint8_t *p, int src, int dest) {
  int32_t rel = (int32_t)(dest - (src + 5));
  put_u32(p, (uint32_t)rel);
}

static void fill_bytes(uint8_t *p, uint8_t b, int n) {
  int i;
  for (i = 0; i < n; i++) {
    p[i] = b;
  }
}

static const uint8_t *cc_bytes(void) {
  if (!cc_ready) {
    fill_bytes(cc_pad, 0xCC, DLL_CAVE_LEN);
    cc_ready = 1;
  }
  return cc_pad;
}

static int add_site(Site *sites, int n, int off, const uint8_t *original,
                    const uint8_t *patched, int len, const char *label) {
  if (n < 0 || n >= MAX_SITES || len <= 0 || len > MAX_PATCH) {
    return -1;
  }
  sites[n].off = off;
  sites[n].original = original;
  memcpy(sites[n].patched, patched, (size_t)len);
  sites[n].len = len;
  sites[n].label = label;
  return n + 1;
}

static const uint8_t k_intro_w[] = {0xBF, 0x80, 0x02, 0x00, 0x00};
static const uint8_t k_intro_h[] = {0x68, 0xE0, 0x01, 0x00, 0x00};
static const uint8_t k_movie_w[] = {0x00, 0x00, 0x20, 0x44};
static const uint8_t k_movie_h[] = {0x00, 0x00, 0xF0, 0x43};
static const uint8_t k_push_768[] = {0x68, 0x00, 0x03, 0x00, 0x00};
static const uint8_t k_push_1024[] = {0x68, 0x00, 0x04, 0x00, 0x00};
static const uint8_t k_skip[] = {
    0x68, 0x38, 0x0A, 0x8C, 0x00, 0x68, 0xAD, 0x09, 0x00, 0x00, 0x68, 0xC0,
    0x07, 0x8C, 0x00, 0xFF, 0x15, 0x38, 0x73, 0x83, 0x00, 0x83, 0xC4, 0x0C};
static const uint8_t k_fallback_w[] = {0x20, 0x03, 0x00, 0x00};
static const uint8_t k_fallback_h[] = {0x58, 0x02, 0x00, 0x00};
static const uint8_t k_load[] = {0xA3, 0x7C, 0x08, 0x93, 0x00, 0x8B,
                                 0x85, 0x50, 0xFF, 0xFF, 0xFF, 0xA3,
                                 0x78, 0x08, 0x93, 0x00};
static const uint8_t k_saved_h[] = {0xFF, 0x35, 0x78, 0x08, 0x93, 0x00};
static const uint8_t k_saved_w[] = {0xFF, 0x35, 0x7C, 0x08, 0x93, 0x00};
static const uint8_t k_zeros[EXE_CAVE_LEN] = {0};

static const uint8_t k_a3_screen[] = {0xA3, 0x00, 0x20, 0x18, 0x18};
static const uint8_t k_mov_w_0d[] = {0x89, 0x0D, 0x00, 0x20, 0x18, 0x18};
static const uint8_t k_mov_w_15[] = {0x89, 0x15, 0x00, 0x20, 0x18, 0x18};
static const uint8_t k_a3_mode[] = {0xA3, 0xB0, 0x0A, 0x48, 0x18};
static const uint8_t k_h_3d[] = {0x89, 0x3D, 0x20, 0x20, 0x18, 0x18};
static const uint8_t k_h_0d[] = {0x89, 0x0D, 0x20, 0x20, 0x18, 0x18};
static const uint8_t k_h_15[] = {0x89, 0x15, 0x20, 0x20, 0x18, 0x18};
static const uint8_t k_h_a3[] = {0xA3, 0x20, 0x20, 0x18, 0x18};
static const uint8_t k_h_mode[] = {0x89, 0x0D, 0xFC, 0x18, 0x4B, 0x18};

static void exe_cave_bytes(uint8_t *out, int width, int height) {
  out[0] = 0xC7;
  out[1] = 0x05;
  out[2] = 0x7C;
  out[3] = 0x08;
  out[4] = 0x93;
  out[5] = 0x00;
  put_u32(out + 6, (uint32_t)width);
  out[10] = 0xC7;
  out[11] = 0x05;
  out[12] = 0x78;
  out[13] = 0x08;
  out[14] = 0x93;
  out[15] = 0x00;
  put_u32(out + 16, (uint32_t)height);
  out[20] = 0xC3;
}

static void ddraw_cave_bytes(uint8_t *out, int width, int height) {
  out[0] = 0xC7;
  out[1] = 0x05;
  out[2] = 0x00;
  out[3] = 0x20;
  out[4] = 0x18;
  out[5] = 0x18;
  put_u32(out + 6, (uint32_t)width);
  out[10] = 0xC7;
  out[11] = 0x05;
  out[12] = 0x20;
  out[13] = 0x20;
  out[14] = 0x18;
  out[15] = 0x18;
  put_u32(out + 16, (uint32_t)height);
  out[20] = 0xC7;
  out[21] = 0x05;
  out[22] = 0xB0;
  out[23] = 0x0A;
  out[24] = 0x48;
  out[25] = 0x18;
  put_u32(out + 26, (uint32_t)width);
  out[30] = 0xC7;
  out[31] = 0x05;
  out[32] = 0xFC;
  out[33] = 0x18;
  out[34] = 0x4B;
  out[35] = 0x18;
  put_u32(out + 36, (uint32_t)height);
  out[40] = 0xC3;
}

static int exe_sites(Site *sites, int width, int height) {
  uint8_t push_w[5], push_h[5], intro_w[5], movie_w[4], movie_h[4];
  uint8_t skip[24], load[16], cave[EXE_CAVE_LEN], saved_h[6], saved_w[6];
  uint8_t fb_w[4], fb_h[4];
  int n = 0;

  push_w[0] = 0x68;
  put_u32(push_w + 1, (uint32_t)width);
  push_h[0] = 0x68;
  put_u32(push_h + 1, (uint32_t)height);
  intro_w[0] = 0xBF;
  put_u32(intro_w + 1, (uint32_t)width);
  put_f32(movie_w, width);
  put_f32(movie_h, height);
  put_u32(fb_w, (uint32_t)width);
  put_u32(fb_h, (uint32_t)height);
  skip[0] = 0xEB;
  skip[1] = 0x2D;
  fill_bytes(skip + 2, 0x90, 22);
  load[0] = 0xE8;
  put_rel32(load + 1, EXE_BASE + 0x1D80D1, EXE_BASE + EXE_CAVE);
  fill_bytes(load + 5, 0x90, 11);
  exe_cave_bytes(cave, width, height);
  memcpy(saved_h, push_h, 5);
  saved_h[5] = 0x90;
  memcpy(saved_w, push_w, 5);
  saved_w[5] = 0x90;

  n = add_site(sites, n, 0x142719, k_intro_w, intro_w, 5, "intro width");
  n = add_site(sites, n, 0x14271E, k_intro_h, push_h, 5, "intro height");
  n = add_site(sites, n, 0x1439DE, k_movie_w, movie_w, 4, "movie rect width");
  n = add_site(sites, n, 0x1439E8, k_movie_h, movie_h, 4, "movie rect height");
  n = add_site(sites, n, 0x143C8F, k_push_768, push_h, 5, "post-intro height");
  n = add_site(sites, n, 0x143C94, k_push_1024, push_w, 5, "post-intro width");
  n = add_site(sites, n, 0x140B07, k_skip, skip, 24, "skip invalid SetMode");
  n = add_site(sites, n, 0x144707, k_fallback_w, fb_w, 4, "fallback width");
  n = add_site(sites, n, 0x144711, k_fallback_h, fb_h, 4, "fallback height");
  n = add_site(sites, n, 0x1D80D1, k_load, load, 16, "registry load");
  n = add_site(sites, n, EXE_CAVE, k_zeros, cave, EXE_CAVE_LEN, "exe cave");
  n = add_site(sites, n, 0x2768E2, k_push_768, push_h, 5, "menu reset height");
  n = add_site(sites, n, 0x2768ED, k_push_1024, push_w, 5, "menu reset width");
  n = add_site(sites, n, 0x2770BC, k_push_768, push_h, 5, "match start height");
  n = add_site(sites, n, 0x2770C1, k_push_1024, push_w, 5, "match start width");
  n = add_site(sites, n, 0x277357, k_push_768, push_h, 5,
               "match start 2 height");
  n = add_site(sites, n, 0x27735C, k_push_1024, push_w, 5,
               "match start 2 width");
  n = add_site(sites, n, 0x2777D9, k_push_768, push_h, 5,
               "return to menu height");
  n = add_site(sites, n, 0x2777DE, k_push_1024, push_w, 5,
               "return to menu width");
  n = add_site(sites, n, 0x2789A1, k_push_768, push_h, 5,
               "options default height");
  n = add_site(sites, n, 0x2789A6, k_push_1024, push_w, 5,
               "options default width");
  n = add_site(sites, n, 0x276BFE, k_saved_h, saved_h, 6,
               "saved-res apply height");
  n = add_site(sites, n, 0x276C04, k_saved_w, saved_w, 6,
               "saved-res apply width");
  n = add_site(sites, n, 0x276F2D, k_saved_h, saved_h, 6,
               "saved-res apply 2 height");
  n = add_site(sites, n, 0x276F33, k_saved_w, saved_w, 6,
               "saved-res apply 2 width");
  n = add_site(sites, n, 0x27830F, k_saved_h, saved_h, 6,
               "saved-res apply 3 height");
  n = add_site(sites, n, 0x278317, k_saved_w, saved_w, 6,
               "saved-res apply 3 width");
  n = add_site(sites, n, 0x278965, k_saved_h, saved_h, 6,
               "saved-res apply 4 height");
  n = add_site(sites, n, 0x27896D, k_saved_w, saved_w, 6,
               "saved-res apply 4 width");
  return n;
}

static int add_width_store(Site *sites, int n, int off, const uint8_t *old,
                           int length, const char *label) {
  uint8_t patched[8];
  patched[0] = 0xE8;
  put_rel32(patched + 1, DDRAW_BASE + off, DDRAW_BASE + DDRAW_CAVE);
  fill_bytes(patched + 5, 0x90, length - 5);
  return add_site(sites, n, off, old, patched, length, label);
}

static int add_nops(Site *sites, int n, int off, const uint8_t *old, int length,
                    const char *label) {
  uint8_t patched[8];
  fill_bytes(patched, 0x90, length);
  return add_site(sites, n, off, old, patched, length, label);
}

static int ddraw_sites(Site *sites, int width, int height) {
  uint8_t cave[DLL_CAVE_LEN];
  int n = 0;
  ddraw_cave_bytes(cave, width, height);
  n = add_site(sites, n, DDRAW_CAVE, cc_bytes(), cave, DLL_CAVE_LEN,
               "wrapper cave");
  n = add_width_store(sites, n, 0x1E8DF, k_a3_screen, 5,
                      "wrapper size store 0x1E8DF");
  n = add_width_store(sites, n, 0x2023B, k_a3_screen, 5,
                      "wrapper size store 0x2023B");
  n = add_width_store(sites, n, 0x44EBB, k_a3_screen, 5,
                      "wrapper size store 0x44EBB");
  n = add_width_store(sites, n, 0x45568, k_mov_w_0d, 6,
                      "wrapper size store 0x45568");
  n = add_width_store(sites, n, 0x45920, k_mov_w_0d, 6,
                      "wrapper size store 0x45920");
  n = add_width_store(sites, n, 0x1C9A7, k_mov_w_15, 6,
                      "wrapper size store 0x1C9A7");
  n = add_width_store(sites, n, 0x1ED89, k_mov_w_15, 6,
                      "wrapper size store 0x1ED89");
  n = add_width_store(sites, n, 0x206DC, k_mov_w_15, 6,
                      "wrapper size store 0x206DC");
  n = add_width_store(sites, n, 0x4BD93, k_a3_mode, 5,
                      "wrapper size store 0x4BD93");
  n = add_width_store(sites, n, 0x4BDAA, k_a3_mode, 5,
                      "wrapper size store 0x4BDAA");
  n = add_width_store(sites, n, 0x4BDBD, k_a3_mode, 5,
                      "wrapper size store 0x4BDBD");
  n = add_nops(sites, n, 0x1E8E4, k_h_3d, 6, "wrapper height store 0x1E8E4");
  n = add_nops(sites, n, 0x20240, k_h_3d, 6, "wrapper height store 0x20240");
  n = add_nops(sites, n, 0x44EC0, k_h_0d, 6, "wrapper height store 0x44EC0");
  n = add_nops(sites, n, 0x45574, k_h_15, 6, "wrapper height store 0x45574");
  n = add_nops(sites, n, 0x4592C, k_h_15, 6, "wrapper height store 0x4592C");
  n = add_nops(sites, n, 0x1C9AD, k_h_a3, 5, "wrapper height store 0x1C9AD");
  n = add_nops(sites, n, 0x1ED96, k_h_a3, 5, "wrapper height store 0x1ED96");
  n = add_nops(sites, n, 0x206E2, k_h_a3, 5, "wrapper height store 0x206E2");
  n = add_nops(sites, n, 0x4BD9E, k_h_mode, 6, "wrapper height store 0x4BD9E");
  n = add_nops(sites, n, 0x4BDC5, k_h_mode, 6, "wrapper height store 0x4BDC5");
  return n;
}

static int apply_site(uint8_t *buf, size_t size, const Site *s, int revert) {
  const uint8_t *want = revert ? s->original : s->patched;
  const uint8_t *other = revert ? s->patched : s->original;
  if (s->off < 0 || (size_t)s->off + (size_t)s->len > size) {
    return failf("%s: offset 0x%X is outside the file", s->label, s->off);
  }
  if (memcmp(buf + s->off, want, (size_t)s->len) == 0) {
    printf("  already %s %s\n", revert ? "original" : "patched", s->label);
    return 0;
  }
  if (memcmp(buf + s->off, other, (size_t)s->len) != 0) {
    return failf("%s: unexpected bytes at 0x%X. This is not the Gold Edition "
                 "build this patch knows",
                 s->label, s->off);
  }
  memcpy(buf + s->off, want, (size_t)s->len);
  printf("  %s %s\n", revert ? "restored" : "patched", s->label);
  return 0;
}

static int file_size_ok(const char *path, size_t want, size_t *got) {
  FILE *f = fopen(path, "rb");
  long n;
  if (!f) {
    return failf("missing %s", path);
  }
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return failf("cannot read %s", path);
  }
  n = ftell(f);
  fclose(f);
  if (n < 0) {
    return failf("cannot read %s", path);
  }
  *got = (size_t)n;
  if ((size_t)n != want) {
    return failf("%s is %ld bytes, expected %zu. This patch only knows the "
                 "Steam Gold Edition build",
                 path, n, want);
  }
  return 0;
}

static uint8_t *read_exact(const char *path, size_t want) {
  size_t got = 0;
  FILE *f;
  uint8_t *buf;
  if (file_size_ok(path, want, &got) != 0) {
    return NULL;
  }
  f = fopen(path, "rb");
  if (!f) {
    failf("missing %s", path);
    return NULL;
  }
  buf = malloc(want);
  if (!buf) {
    fclose(f);
    failf("out of memory");
    return NULL;
  }
  if (fread(buf, 1, want, f) != want) {
    free(buf);
    fclose(f);
    failf("cannot read %s", path);
    return NULL;
  }
  fclose(f);
  return buf;
}

static int write_exact(const char *path, const uint8_t *data, size_t n) {
  char tmp[4096];
  FILE *f;
  int nw;
  nw = snprintf(tmp, sizeof tmp, "%s.tmp", path);
  if (nw < 0 || (size_t)nw >= sizeof tmp) {
    return failf("path too long");
  }
  f = fopen(tmp, "wb");
  if (!f) {
    return failf("cannot write %s", tmp);
  }
  if (fwrite(data, 1, n, f) != n) {
    fclose(f);
    remove(tmp);
    return failf("cannot write %s", tmp);
  }
  if (fclose(f) != 0) {
    remove(tmp);
    return failf("cannot write %s", tmp);
  }
  remove(path);
  if (rename(tmp, path) != 0) {
    remove(tmp);
    return failf("cannot replace %s", path);
  }
  return 0;
}

static int join_path(char *out, size_t out_n, const char *dir,
                     const char *name) {
  size_t len = strlen(dir);
  int slash = len > 0 && (dir[len - 1] == '/' || dir[len - 1] == '\\');
  int nw = snprintf(out, out_n, slash ? "%s%s" : "%s/%s", dir, name);
  if (nw < 0 || (size_t)nw >= out_n) {
    return failf("path too long");
  }
  return 0;
}

static int exists_file(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    return 0;
  }
  fclose(f);
  return 1;
}

static int find_aoc(const char *dir, char *out, size_t out_n) {
  char nested[4096];
  char exe[4096];
  if (join_path(exe, sizeof exe, dir, "EE-AOC.exe") != 0) {
    return -1;
  }
  if (exists_file(exe)) {
    snprintf(out, out_n, "%s", dir);
    return 0;
  }
  if (join_path(nested, sizeof nested, dir,
                "Empire Earth - The Art of Conquest") != 0) {
    return -1;
  }
  if (join_path(exe, sizeof exe, nested, "EE-AOC.exe") != 0) {
    return -1;
  }
  if (exists_file(exe)) {
    snprintf(out, out_n, "%s", nested);
    return 0;
  }
  return failf("%s is not an Art of Conquest folder", dir);
}

static int installed_size(const uint8_t *data, size_t n, int *width,
                          int *height) {
  const uint8_t *cave;
  int i;
  int zeros = 1;
  if (n < EXE_CAVE + EXE_CAVE_LEN) {
    return 0;
  }
  cave = data + EXE_CAVE;
  for (i = 0; i < EXE_CAVE_LEN; i++) {
    if (cave[i] != 0) {
      zeros = 0;
      break;
    }
  }
  if (zeros) {
    return 0;
  }
  if (cave[0] == 0xC7 && cave[1] == 0x05 && cave[10] == 0xC7 &&
      cave[11] == 0x05 && cave[20] == 0xC3) {
    *width =
        (int)(cave[6] | (cave[7] << 8) | (cave[8] << 16) | (cave[9] << 24));
    *height =
        (int)(cave[16] | (cave[17] << 8) | (cave[18] << 16) | (cave[19] << 24));
    return 1;
  }
  return 0;
}

static int wrapper_size(const uint8_t *cave, int *width, int *height) {
  if (cave[40] != 0xC3 || cave[0] != 0xC7 || cave[1] != 0x05 ||
      cave[10] != 0xC7 || cave[11] != 0x05) {
    return 0;
  }
  *width = (int)(cave[6] | (cave[7] << 8) | (cave[8] << 16) | (cave[9] << 24));
  *height =
      (int)(cave[16] | (cave[17] << 8) | (cave[18] << 16) | (cave[19] << 24));
  return 1;
}

static int transform(const char *dir, int width, int height, int revert) {
  char aoc[4096];
  char exe_path[4096];
  uint8_t *exe;
  Site sites[MAX_SITES];
  int count;
  int i;
  if (find_aoc(dir, aoc, sizeof aoc) != 0) {
    return -1;
  }
  if (join_path(exe_path, sizeof exe_path, aoc, "EE-AOC.exe") != 0) {
    return -1;
  }
  exe = read_exact(exe_path, EXE_SIZE);
  if (!exe) {
    return -1;
  }
  count = exe_sites(sites, width, height);
  if (count < 0) {
    free(exe);
    return failf("internal site list is too long");
  }
  printf("%s %dx%d\n%s\nEE-AOC.exe\n", revert ? "revert" : "apply", width,
         height, aoc);
  for (i = 0; i < count; i++) {
    if (apply_site(exe, EXE_SIZE, &sites[i], revert) != 0) {
      free(exe);
      return -1;
    }
  }
  if (write_exact(exe_path, exe, EXE_SIZE) != 0) {
    free(exe);
    return -1;
  }
  free(exe);
  return 0;
}

static int restore_aspect(const char *path) {
  FILE *f;
  char *text;
  long n;
  char *hit;
  size_t rest;
  f = fopen(path, "rb");
  if (!f) {
    return 0;
  }
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return failf("cannot read %s", path);
  }
  n = ftell(f);
  if (n < 0 || n > 1024 * 1024) {
    fclose(f);
    return failf("cannot read %s", path);
  }
  rewind(f);
  text = malloc((size_t)n + 1);
  if (!text) {
    fclose(f);
    return failf("out of memory");
  }
  if (fread(text, 1, (size_t)n, f) != (size_t)n) {
    free(text);
    fclose(f);
    return failf("cannot read %s", path);
  }
  fclose(f);
  text[n] = 0;
  hit = strstr(text, "aspect=disabled");
  if (!hit) {
    free(text);
    return 0;
  }
  memcpy(hit, "aspect=enabled ", 15);
  /* "aspect=disabled" is 15 chars, "aspect=enabled" is 14. Shift the tail. */
  rest = strlen(hit + 15) + 1;
  memmove(hit + 14, hit + 15, rest);
  if (write_exact(path, (uint8_t *)text, strlen(text)) != 0) {
    free(text);
    return -1;
  }
  free(text);
  printf("  dxcfg.ini: aspect=enabled\n");
  return 0;
}

static int restore_bpp(uint8_t *exe) {
  static const uint8_t changed[4] = {0x20, 0x00, 0x00, 0x00};
  static const uint8_t orig[4] = {0x10, 0x00, 0x00, 0x00};
  if (memcmp(exe + 0x14471B, changed, 4) == 0) {
    memcpy(exe + 0x14471B, orig, 4);
    return 1;
  }
  return 0;
}

static int restore_old_files(const char *dir) {
  char aoc[4096];
  char exe_path[4096];
  char dll_path[4096];
  char ini_path[4096];
  uint8_t *exe;
  uint8_t *dll;
  int width = 0;
  int height = 0;
  int i;
  if (find_aoc(dir, aoc, sizeof aoc) != 0) {
    return -1;
  }
  if (join_path(exe_path, sizeof exe_path, aoc, "EE-AOC.exe") != 0) {
    return -1;
  }
  if (join_path(dll_path, sizeof dll_path, aoc, "ddraw.dll") != 0) {
    return -1;
  }
  if (join_path(ini_path, sizeof ini_path, aoc, "dxcfg.ini") != 0) {
    return -1;
  }
  exe = read_exact(exe_path, EXE_SIZE);
  if (!exe) {
    return -1;
  }
  if (restore_bpp(exe)) {
    if (write_exact(exe_path, exe, EXE_SIZE) != 0) {
      free(exe);
      return -1;
    }
    printf("  restored color depth\n");
  }
  free(exe);
  dll = read_exact(dll_path, DDRAW_SIZE);
  if (!dll) {
    return -1;
  }
  if (wrapper_size(dll + DDRAW_CAVE, &width, &height)) {
    Site sites[MAX_SITES];
    int count = ddraw_sites(sites, width, height);
    printf("ddraw.dll\n");
    for (i = 0; i < count; i++) {
      if (apply_site(dll, DDRAW_SIZE, &sites[i], 1) != 0) {
        free(dll);
        return -1;
      }
    }
    if (write_exact(dll_path, dll, DDRAW_SIZE) != 0) {
      free(dll);
      return -1;
    }
  }
  free(dll);
  return restore_aspect(ini_path);
}

static int eq_ci(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
      return 0;
    }
    a++;
    b++;
  }
  return *a == 0 && *b == 0;
}

static int exe_dir(char *out, size_t out_n) {
#ifdef _WIN32
  char buf[4096];
  DWORD n = GetModuleFileNameA(NULL, buf, sizeof buf);
  char *slash;
  if (n == 0 || n >= sizeof buf) {
    return failf("cannot find this program");
  }
  slash = strrchr(buf, '\\');
  if (!slash) {
    slash = strrchr(buf, '/');
  }
  if (!slash) {
    return failf("cannot find this program");
  }
  *slash = 0;
  if (strlen(buf) + 1 > out_n) {
    return failf("path too long");
  }
  memcpy(out, buf, strlen(buf) + 1);
  return 0;
#else
  char buf[4096];
  ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
  char *slash;
  if (n < 0 || n >= (ssize_t)sizeof buf) {
    return failf("cannot find this program");
  }
  buf[n] = 0;
  slash = strrchr(buf, '/');
  if (!slash) {
    return failf("cannot find this program");
  }
  *slash = 0;
  if (strlen(buf) + 1 > out_n) {
    return failf("path too long");
  }
  memcpy(out, buf, strlen(buf) + 1);
  return 0;
#endif
}

static int load_resolution(const char *path, int *width, int *height) {
  FILE *f = fopen(path, "rb");
  char line[256];
  int saw_w = 0;
  int saw_h = 0;
  if (!f) {
    return failf("missing %s. It needs width and height", path);
  }
  while (fgets(line, sizeof line, f)) {
    char *hash = strchr(line, '#');
    char *eq;
    char *key;
    char *val;
    if (hash) {
      *hash = 0;
    }
    eq = strchr(line, '=');
    if (!eq) {
      continue;
    }
    *eq = 0;
    key = line;
    val = eq + 1;
    while (*key && isspace((unsigned char)*key)) {
      key++;
    }
    while (*val && isspace((unsigned char)*val)) {
      val++;
    }
    {
      char *end = key + strlen(key);
      while (end > key && isspace((unsigned char)end[-1])) {
        *--end = 0;
      }
      end = val + strlen(val);
      while (end > val && isspace((unsigned char)end[-1])) {
        *--end = 0;
      }
    }
    if (eq_ci(key, "width")) {
      *width = atoi(val);
      saw_w = 1;
    } else if (eq_ci(key, "height")) {
      *height = atoi(val);
      saw_h = 1;
    }
  }
  fclose(f);
  if (!saw_w || !saw_h) {
    return failf("%s must set width and height, for example: width = 2560",
                 path);
  }
  if (*width < 640 || *height < 480 || *width > 7680 || *height > 4320) {
    return failf("width/height looks wrong");
  }
  return 0;
}

int main(int argc, char **argv) {
  char dir[4096];
  char conf[4096];
  char exe_path[4096];
  int width = 0;
  int height = 0;
  const char *command = "apply";
  uint8_t *exe;
  if (exe_dir(dir, sizeof dir) != 0) {
    fprintf(stderr, "%s\n", errbuf);
    return 1;
  }
  if (argc > 1) {
    command = argv[1];
  }
  if (!eq_ci(command, "apply") && !eq_ci(command, "revert")) {
    fprintf(stderr, "usage: ee-resolution-patch apply\n");
    fprintf(stderr, "       ee-resolution-patch revert\n");
    return 1;
  }
  if (join_path(conf, sizeof conf, dir, "resolution.conf") != 0) {
    fprintf(stderr, "%s\n", errbuf);
    return 1;
  }
  if (load_resolution(conf, &width, &height) != 0) {
    fprintf(stderr, "%s\n", errbuf);
    return 1;
  }
  if (eq_ci(command, "revert")) {
    if (join_path(exe_path, sizeof exe_path, dir, "EE-AOC.exe") != 0) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
    exe = read_exact(exe_path, EXE_SIZE);
    if (!exe) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
    installed_size(exe, EXE_SIZE, &width, &height);
    free(exe);
    if (transform(dir, width, height, 1) != 0) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
  } else {
    char aoc[4096];
    int old_w = 0;
    int old_h = 0;
    if (find_aoc(dir, aoc, sizeof aoc) != 0 ||
        join_path(exe_path, sizeof exe_path, aoc, "EE-AOC.exe") != 0) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
    exe = read_exact(exe_path, EXE_SIZE);
    if (!exe) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
    if (installed_size(exe, EXE_SIZE, &old_w, &old_h) &&
        (old_w != width || old_h != height)) {
      printf("switching %dx%d to %dx%d\n", old_w, old_h, width, height);
      free(exe);
      if (transform(dir, old_w, old_h, 1) != 0) {
        fprintf(stderr, "%s\n", errbuf);
        return 1;
      }
    } else {
      free(exe);
    }
    if (transform(dir, width, height, 0) != 0) {
      fprintf(stderr, "%s\n", errbuf);
      return 1;
    }
    printf("Game should be patched.\n");
  }
  if (restore_old_files(dir) != 0) {
    fprintf(stderr, "%s\n", errbuf);
    return 1;
  }
  return 0;
}
