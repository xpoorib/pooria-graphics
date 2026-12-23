#include "pgx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- allocation / basic ops -------------------------------------------- */
static bool dims_ok(int w, int h) {
  if (w < 1 || h < 1 || w > PGX_MAX_DIM || h > PGX_MAX_DIM) {
    pgx_set_error("image dimensions %dx%d are outside 1..%d", w, h, PGX_MAX_DIM);
    return false;
  }
  if ((size_t)w * (size_t)h > (size_t)1 << 26) {
    pgx_set_error("image is too large (%dx%d)", w, h);
    return false;
  }
  return true;
}

PgxImage *pgx_image_new(int w, int h, pgx_color fill) {
  if (!dims_ok(w, h)) return NULL;
  PgxImage *img = (PgxImage *)calloc(1, sizeof *img);
  if (!img) { pgx_set_error("out of memory"); return NULL; }
  img->px = (pgx_color *)malloc((size_t)w * (size_t)h * sizeof *img->px);
  if (!img->px) { free(img); pgx_set_error("out of memory"); return NULL; }
  img->w = w; img->h = h;
  for (long i = 0; i < (long)w * h; i++) img->px[i] = fill;
  return img;
}
void pgx_image_free(PgxImage *img) {
  if (img) { free(img->px); free(img); }
}
PgxImage *pgx_image_clone(const PgxImage *img) {
  if (!img) { pgx_set_error("cannot clone a nil image"); return NULL; }
  PgxImage *out = pgx_image_new(img->w, img->h, 0);
  if (out) memcpy(out->px, img->px, (size_t)img->w * img->h * sizeof *out->px);
  return out;
}
bool pgx_image_set_pixel(PgxImage *img, int x, int y, pgx_color c) {
  if (!img) { pgx_set_error("nil image"); return false; }
  if (x < 0 || y < 0 || x >= img->w || y >= img->h) {
    pgx_set_error("pixel (%d,%d) is outside %dx%d image", x, y, img->w, img->h);
    return false;
  }
  img->px[(size_t)y * img->w + x] = c;
  return true;
}
pgx_color pgx_image_get_pixel(const PgxImage *img, int x, int y) {
  if (!img || x < 0 || y < 0 || x >= img->w || y >= img->h) return 0;
  return img->px[(size_t)y * img->w + x];
}
bool pgx_image_fill(PgxImage *img, pgx_color c) {
  if (!img) { pgx_set_error("nil image"); return false; }
  for (long i = 0; i < (long)img->w * img->h; i++) img->px[i] = c;
  return true;
}
bool pgx_image_invert(PgxImage *img) {
  if (!img) { pgx_set_error("nil image"); return false; }
  for (long i = 0; i < (long)img->w * img->h; i++) {
    pgx_color c = img->px[i];
    img->px[i] = pgx_rgba(255 - pgx_red(c), 255 - pgx_green(c), 255 - pgx_blue(c), pgx_alpha(c));
  }
  return true;
}
bool pgx_image_grayscale(PgxImage *img) {
  if (!img) { pgx_set_error("nil image"); return false; }
  for (long i = 0; i < (long)img->w * img->h; i++) {
    pgx_color c = img->px[i];
    int lum = (pgx_red(c) * 299 + pgx_green(c) * 587 + pgx_blue(c) * 114) / 1000;
    img->px[i] = pgx_rgba(lum, lum, lum, pgx_alpha(c));
  }
  return true;
}
bool pgx_image_threshold(PgxImage *img, int level) {
  if (!img) { pgx_set_error("nil image"); return false; }
  if (level < 0 || level > 255) { pgx_set_error("threshold %d is outside 0..255", level); return false; }
  for (long i = 0; i < (long)img->w * img->h; i++) {
    pgx_color c = img->px[i];
    int lum = (pgx_red(c) * 299 + pgx_green(c) * 587 + pgx_blue(c) * 114) / 1000;
    int v = lum >= level ? 255 : 0;
    img->px[i] = pgx_rgba(v, v, v, pgx_alpha(c));
  }
  return true;
}
bool pgx_image_blend(PgxImage *dst, const PgxImage *src, double alpha) {
  if (!dst || !src) { pgx_set_error("nil image in blend"); return false; }
  if (alpha < 0.0) alpha = 0.0;
  if (alpha > 1.0) alpha = 1.0;
  int w = dst->w < src->w ? dst->w : src->w;
  int h = dst->h < src->h ? dst->h : src->h;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      pgx_color s = src->px[(size_t)y * src->w + x];
      if (alpha != 1.0)
        s = pgx_rgba(pgx_red(s), pgx_green(s), pgx_blue(s),
                     (int)(pgx_alpha(s) * alpha + 0.5));
      dst->px[(size_t)y * dst->w + x] = pgx_blend(PGX_BLEND_OVER, s, dst->px[(size_t)y * dst->w + x]);
    }
  return true;
}
bool pgx_image_flip_h(PgxImage *img) {
  if (!img) { pgx_set_error("nil image"); return false; }
  for (int y = 0; y < img->h; y++)
    for (int x = 0; x < img->w / 2; x++) {
      pgx_color t = img->px[(size_t)y * img->w + x];
      img->px[(size_t)y * img->w + x] = img->px[(size_t)y * img->w + (img->w - 1 - x)];
      img->px[(size_t)y * img->w + (img->w - 1 - x)] = t;
    }
  return true;
}
bool pgx_image_flip_v(PgxImage *img) {
  if (!img) { pgx_set_error("nil image"); return false; }
  for (int y = 0; y < img->h / 2; y++)
    for (int x = 0; x < img->w; x++) {
      pgx_color t = img->px[(size_t)y * img->w + x];
      img->px[(size_t)y * img->w + x] = img->px[(size_t)(img->h - 1 - y) * img->w + x];
      img->px[(size_t)(img->h - 1 - y) * img->w + x] = t;
    }
  return true;
}
PgxImage *pgx_image_crop(const PgxImage *img, int x, int y, int w, int h) {
  if (!img) { pgx_set_error("nil image"); return NULL; }
  if (w < 1 || h < 1 || x < 0 || y < 0 || x + w > img->w || y + h > img->h) {
    pgx_set_error("crop rect (%d,%d %dx%d) is outside %dx%d", x, y, w, h, img->w, img->h);
    return NULL;
  }
  PgxImage *out = pgx_image_new(w, h, 0);
  if (!out) return NULL;
  for (int j = 0; j < h; j++)
    memcpy(out->px + (size_t)j * w, img->px + (size_t)(y + j) * img->w + x,
           (size_t)w * sizeof *out->px);
  return out;
}
static pgx_color sample_nearest(const PgxImage *img, double sx, double sy, int repeat) {
  int x, y;
  if (repeat) {
    x = (int)floor(sx);
    y = (int)floor(sy);
    x %= img->w; if (x < 0) x += img->w;
    y %= img->h; if (y < 0) y += img->h;
  } else {
    x = (int)floor(sx);
    y = (int)floor(sy);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= img->w) x = img->w - 1;
    if (y >= img->h) y = img->h - 1;
  }
  return img->px[(size_t)y * img->w + x];
}
PgxImage *pgx_image_resize(const PgxImage *img, int w, int h, int filter) {
  if (!img) { pgx_set_error("nil image"); return NULL; }
  PgxImage *out = pgx_image_new(w, h, 0);
  if (!out) return NULL;
  if (filter != PGX_FILTER_BILINEAR) filter = PGX_FILTER_NEAREST;
  for (int y = 0; y < h; y++) {
    double sy = (y + 0.5) * (double)img->h / (double)h - 0.5;
    for (int x = 0; x < w; x++) {
      double sx = (x + 0.5) * (double)img->w / (double)w - 0.5;
      if (filter == PGX_FILTER_NEAREST) {
        out->px[(size_t)y * w + x] = sample_nearest(img, sx, sy, 0);
      } else {
        int x0 = (int)floor(sx), y0 = (int)floor(sy);
        double fx = sx - x0, fy = sy - y0;
        int x1 = x0 + 1, y1 = y0 + 1;
        if (x0 < 0) { x0 = 0; x1 = 1; fx = 0.0; }
        if (y0 < 0) { y0 = 0; y1 = 1; fy = 0.0; }
        if (x0 >= img->w) { x0 = img->w - 1; x1 = img->w - 1; }
        if (y0 >= img->h) { y0 = img->h - 1; y1 = img->h - 1; }
        if (x1 >= img->w) x1 = img->w - 1;
        if (y1 >= img->h) y1 = img->h - 1;
        pgx_color c00 = img->px[(size_t)y0 * img->w + x0], c10 = img->px[(size_t)y0 * img->w + x1];
        pgx_color c01 = img->px[(size_t)y1 * img->w + x0], c11 = img->px[(size_t)y1 * img->w + x1];
        double wr = (1 - fx) * (1 - fy), xr = fx * (1 - fy), yr = (1 - fx) * fy, zr = fx * fy;
        out->px[(size_t)y * w + x] = pgx_rgba(
            (int)(pgx_red(c00) * wr + pgx_red(c10) * xr + pgx_red(c01) * yr + pgx_red(c11) * zr + 0.5),
            (int)(pgx_green(c00) * wr + pgx_green(c10) * xr + pgx_green(c01) * yr + pgx_green(c11) * zr + 0.5),
            (int)(pgx_blue(c00) * wr + pgx_blue(c10) * xr + pgx_blue(c01) * yr + pgx_blue(c11) * zr + 0.5),
            (int)(pgx_alpha(c00) * wr + pgx_alpha(c10) * xr + pgx_alpha(c01) * yr + pgx_alpha(c11) * zr + 0.5));
      }
    }
  }
  return out;
}
bool pgx_image_box_blur(PgxImage *img, int radius) {
  if (!img) { pgx_set_error("nil image"); return false; }
  if (radius < 0) { pgx_set_error("blur radius %d is negative", radius); return false; }
  if (radius == 0) return true;
  PgxImage *src = pgx_image_clone(img);
  if (!src) return false;
  int w = img->w, h = img->h;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      long sr = 0, sg = 0, sb = 0, sa = 0, n = 0;
      for (int yy = y - radius; yy <= y + radius; yy++)
        for (int xx = x - radius; xx <= x + radius; xx++) {
          int cx = xx < 0 ? 0 : (xx >= w ? w - 1 : xx);
          int cy = yy < 0 ? 0 : (yy >= h ? h - 1 : yy);
          pgx_color c = src->px[(size_t)cy * w + cx];
          sr += pgx_red(c); sg += pgx_green(c); sb += pgx_blue(c); sa += pgx_alpha(c); n++;
        }
      img->px[(size_t)y * w + x] = pgx_rgba((int)(sr / n), (int)(sg / n), (int)(sb / n), (int)(sa / n));
    }
  pgx_image_free(src);
  return true;
}
bool pgx_image_from_pixels(PgxImage *img, const pgx_color *px, int n) {
  if (!img || !px) { pgx_set_error("nil image or pixel array"); return false; }
  if (n != img->w * img->h) {
    pgx_set_error("pixel count %d does not match %dx%d (%d)", n, img->w, img->h, img->w * img->h);
    return false;
  }
  memcpy(img->px, px, (size_t)n * sizeof *px);
  return true;
}
bool pgx_image_histogram(const PgxImage *img, int out[256]) {
  if (!img || !out) { pgx_set_error("nil image or histogram buffer"); return false; }
  memset(out, 0, 256 * sizeof *out);
  for (long i = 0; i < (long)img->w * img->h; i++) {
    pgx_color c = img->px[i];
    out[(pgx_red(c) * 299 + pgx_green(c) * 587 + pgx_blue(c) * 114) / 1000]++;
  }
  return true;
}

/* ---- file I/O ------------------------------------------------------------ */
static unsigned char *read_all(const char *path, size_t *size_out) {
  FILE *f = fopen(path, "rb");
  if (!f) { pgx_set_error("cannot open '%s' for reading", path); return NULL; }
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); pgx_set_error("cannot seek in '%s'", path); return NULL; }
  long n = ftell(f);
  if (n < 0 || n > (1 << 26)) { fclose(f); pgx_set_error("file '%s' is too large or unreadable", path); return NULL; }
  rewind(f);
  unsigned char *buf = (unsigned char *)malloc((size_t)n + 1);
  if (!buf) { fclose(f); pgx_set_error("out of memory"); return NULL; }
  if (n > 0 && fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); pgx_set_error("short read on '%s'", path); return NULL; }
  fclose(f);
  buf[n] = 0;
  *size_out = (size_t)n;
  return buf;
}
static bool ppm_token(const unsigned char **cur, const unsigned char *end, char *out, size_t cap) {
  const unsigned char *p = *cur;
  while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
  if (p < end && *p == '#') { while (p < end && *p != '\n') p++; return ppm_token(cur, end, out, cap); }
  if (p >= end) return false;
  size_t n = 0;
  while (p < end && !(*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    if (n + 1 < cap) out[n++] = (char)*p;
    p++;
  }
  out[n] = 0;
  *cur = p;
  return n > 0;
}
static PgxImage *load_ppm(const unsigned char *buf, size_t size) {
  const unsigned char *cur = buf;
  const unsigned char *end = buf + size;
  char tok[32];
  if (!ppm_token(&cur, end, tok, sizeof tok) || strcmp(tok, "P6") != 0) {
    /* P3 handled by caller dispatch on magic; here only P6. */
    pgx_set_error("unsupported PPM magic (expected P6)");
    return NULL;
  }
  char wtok[32], htok[32], mtok[32];
  if (!ppm_token(&cur, end, wtok, sizeof wtok) || !ppm_token(&cur, end, htok, sizeof htok) ||
      !ppm_token(&cur, end, mtok, sizeof mtok)) {
    pgx_set_error("truncated PPM header");
    return NULL;
  }
  int w = atoi(wtok), h = atoi(htok), maxval = atoi(mtok);
  if (maxval != 255) { pgx_set_error("PPM maxval %d is not supported (expected 255)", maxval); return NULL; }
  if (cur < end && (*cur == ' ' || *cur == '\t' || *cur == '\r' || *cur == '\n')) cur++;
  if ((size_t)(end - cur) < (size_t)w * (size_t)h * 3) { pgx_set_error("truncated PPM raster"); return NULL; }
  PgxImage *img = pgx_image_new(w, h, 0);
  if (!img) return NULL;
  for (long i = 0; i < (long)w * h; i++)
    img->px[i] = pgx_rgba(cur[i * 3], cur[i * 3 + 1], cur[i * 3 + 2], 255);
  return img;
}
static PgxImage *load_ppm_ascii(const unsigned char *buf, size_t size) {
  const unsigned char *cur = buf;
  const unsigned char *end = buf + size;
  char tok[32];
  ppm_token(&cur, end, tok, sizeof tok); /* P3 */
  char wtok[32], htok[32], mtok[32];
  if (!ppm_token(&cur, end, wtok, sizeof wtok) || !ppm_token(&cur, end, htok, sizeof htok) ||
      !ppm_token(&cur, end, mtok, sizeof mtok)) {
    pgx_set_error("truncated PPM header");
    return NULL;
  }
  int w = atoi(wtok), h = atoi(htok), maxval = atoi(mtok);
  if (maxval != 255) { pgx_set_error("PPM maxval %d is not supported (expected 255)", maxval); return NULL; }
  PgxImage *img = pgx_image_new(w, h, 0);
  if (!img) return NULL;
  for (long i = 0; i < (long)w * h; i++) {
    char r[32], g[32], b[32];
    if (!ppm_token(&cur, end, r, sizeof r) || !ppm_token(&cur, end, g, sizeof g) ||
        !ppm_token(&cur, end, b, sizeof b)) {
      pgx_image_free(img);
      pgx_set_error("truncated PPM raster");
      return NULL;
    }
    img->px[i] = pgx_rgba(atoi(r), atoi(g), atoi(b), 255);
  }
  return img;
}
static uint16_t rd16(const unsigned char *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static PgxImage *load_bmp(const unsigned char *buf, size_t size) {
  if (size < 54 || buf[0] != 'B' || buf[1] != 'M') { pgx_set_error("not a BMP file"); return NULL; }
  uint32_t data_off = rd32(buf + 10);
  uint32_t hdr = rd32(buf + 14);
  if (hdr < 40) { pgx_set_error("unsupported BMP header size %u", hdr); return NULL; }
  int32_t w = (int32_t)rd32(buf + 18);
  int32_t h = (int32_t)rd32(buf + 22);
  uint16_t planes = rd16(buf + 26), bpp = rd16(buf + 28);
  uint32_t compression = rd32(buf + 30);
  if (w <= 0 || h == 0) { pgx_set_error("invalid BMP dimensions %dx%d", w, h); return NULL; }
  if (compression != 0) { pgx_set_error("compressed BMP is not supported"); return NULL; }
  if (planes != 1 || (bpp != 24 && bpp != 32)) {
    pgx_set_error("BMP bit depth %u is not supported (expected 24 or 32)", bpp);
    return NULL;
  }
  int top_down = h < 0;
  if (top_down) h = -h;
  int bytes = bpp / 8;
  int row_size = ((bytes * w + 3) / 4) * 4;
  if ((size_t)data_off + (size_t)row_size * h > size) { pgx_set_error("truncated BMP raster"); return NULL; }
  PgxImage *img = pgx_image_new(w, h, 0);
  if (!img) return NULL;
  for (int y = 0; y < h; y++) {
    int file_y = top_down ? y : (h - 1 - y);
    const unsigned char *row = buf + data_off + (size_t)file_y * row_size;
    for (int x = 0; x < w; x++) {
      const unsigned char *px = row + (size_t)x * bytes;
      int a = bytes == 4 ? px[3] : 255;
      img->px[(size_t)y * w + x] = pgx_rgba(px[2], px[1], px[0], a);
    }
  }
  return img;
}
PgxImage *pgx_image_load(const char *path) {
  if (!path || !*path) { pgx_set_error("image path is empty"); return NULL; }
  size_t size = 0;
  unsigned char *buf = read_all(path, &size);
  if (!buf) return NULL;
  PgxImage *img = NULL;
  if (size >= 2 && buf[0] == 'P' && buf[1] == '6') img = load_ppm(buf, size);
  else if (size >= 2 && buf[0] == 'P' && buf[1] == '3') img = load_ppm_ascii(buf, size);
  else if (size >= 2 && buf[0] == 'B' && buf[1] == 'M') img = load_bmp(buf, size);
  else if (size >= 8 && buf[0] == 0x89 && buf[1] == 'P' && buf[2] == 'N' && buf[3] == 'G') {
    pgx_set_error("PNG decoding is not implemented in 0.1.0 (PNG export is supported; decode PPM or BMP, or use a PNG decoder)");
  } else {
    pgx_set_error("unrecognised image format for '%s' (supported: PPM, BMP)", path);
  }
  free(buf);
  return img;
}

static bool write_all(const char *path, const void *data, size_t n) {
  FILE *f = fopen(path, "wb");
  if (!f) { pgx_set_error("cannot open '%s' for writing", path); return false; }
  if (n && fwrite(data, 1, n, f) != n) { fclose(f); pgx_set_error("short write on '%s'", path); return false; }
  fclose(f);
  return true;
}
static bool save_ppm(const PgxImage *img, const char *path) {
  char hdr[64];
  int hn = snprintf(hdr, sizeof hdr, "P6\n%d %d\n255\n", img->w, img->h);
  if (hn < 0) { pgx_set_error("internal header error"); return false; }
  unsigned char *raster = (unsigned char *)malloc((size_t)img->w * img->h * 3);
  if (!raster) { pgx_set_error("out of memory"); return false; }
  for (long i = 0; i < (long)img->w * img->h; i++) {
    raster[i * 3] = (unsigned char)pgx_red(img->px[i]);
    raster[i * 3 + 1] = (unsigned char)pgx_green(img->px[i]);
    raster[i * 3 + 2] = (unsigned char)pgx_blue(img->px[i]);
  }
  FILE *f = fopen(path, "wb");
  if (!f) { free(raster); pgx_set_error("cannot open '%s' for writing", path); return false; }
  bool ok = fwrite(hdr, 1, (size_t)hn, f) == (size_t)hn &&
            fwrite(raster, 1, (size_t)img->w * img->h * 3, f) == (size_t)img->w * img->h * 3;
  free(raster);
  fclose(f);
  if (!ok) pgx_set_error("short write on '%s'", path);
  return ok;
}
static void wr16(unsigned char *p, uint16_t v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }
static void wr32(unsigned char *p, uint32_t v) {
  p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
}
static bool save_bmp(const PgxImage *img, const char *path) {
  int w = img->w, h = img->h;
  int row_size = ((3 * w + 3) / 4) * 4;
  uint32_t raster_size = (uint32_t)row_size * (uint32_t)h;
  uint32_t file_size = 54 + raster_size;
  unsigned char *buf = (unsigned char *)calloc(1, file_size);
  if (!buf) { pgx_set_error("out of memory"); return false; }
  buf[0] = 'B'; buf[1] = 'M';
  wr32(buf + 2, file_size); wr32(buf + 10, 54);
  wr32(buf + 14, 40); wr32(buf + 18, (uint32_t)w); wr32(buf + 22, (uint32_t)h);
  wr16(buf + 26, 1); wr16(buf + 28, 24); wr32(buf + 30, 0);
  wr32(buf + 34, raster_size); wr32(buf + 38, 2835); wr32(buf + 42, 2835);
  for (int y = 0; y < h; y++) {
    unsigned char *row = buf + 54 + (size_t)(h - 1 - y) * row_size;
    for (int x = 0; x < w; x++) {
      pgx_color c = img->px[(size_t)y * w + x];
      row[x * 3] = (unsigned char)pgx_blue(c);
      row[x * 3 + 1] = (unsigned char)pgx_green(c);
      row[x * 3 + 2] = (unsigned char)pgx_red(c);
    }
  }
  bool ok = write_all(path, buf, file_size);
  free(buf);
  return ok;
}
static uint32_t pgx_crc32(const unsigned char *data, size_t n, uint32_t crc) {
  static uint32_t table[256];
  static int built = 0;
  if (!built) {
    for (int i = 0; i < 256; i++) {
      uint32_t c = (uint32_t)i;
      for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      table[i] = c;
    }
    built = 1;
  }
  crc ^= 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  return crc ^ 0xFFFFFFFFu;
}
static void put_be32(unsigned char *p, uint32_t v) {
  p[0] = (v >> 24) & 0xFF; p[1] = (v >> 16) & 0xFF; p[2] = (v >> 8) & 0xFF; p[3] = v & 0xFF;
}
static bool save_png(const PgxImage *img, const char *path) {
  /* PNG, colour type 6 (RGBA), 8-bit, filter 0 per row, zlib stored
   * (uncompressed) DEFLATE blocks. No zlib dependency, always valid. */
  size_t raw_size = (size_t)img->h * (1 + (size_t)img->w * 4);
  unsigned char *raw = (unsigned char *)malloc(raw_size);
  if (!raw) { pgx_set_error("out of memory"); return false; }
  size_t off = 0;
  for (int y = 0; y < img->h; y++) {
    raw[off++] = 0;
    for (int x = 0; x < img->w; x++) {
      pgx_color c = img->px[(size_t)y * img->w + x];
      raw[off++] = (unsigned char)pgx_red(c);
      raw[off++] = (unsigned char)pgx_green(c);
      raw[off++] = (unsigned char)pgx_blue(c);
      raw[off++] = (unsigned char)pgx_alpha(c);
    }
  }
  /* zlib stream: header 0x78 0x01, stored blocks (<=65535 bytes), Adler-32 */
  size_t blocks = (raw_size + 65534) / 65535;
  size_t zsize = 2 + raw_size + blocks * 5 + 4;
  unsigned char *z = (unsigned char *)malloc(zsize);
  if (!z) { free(raw); pgx_set_error("out of memory"); return false; }
  z[0] = 0x78; z[1] = 0x01;
  size_t zo = 2, ro = 0;
  while (ro < raw_size) {
    size_t chunk = raw_size - ro > 65535 ? 65535 : raw_size - ro;
    int last = (ro + chunk >= raw_size) ? 1 : 0;
    z[zo++] = (unsigned char)last;
    z[zo++] = (unsigned char)(chunk & 0xFF); z[zo++] = (unsigned char)((chunk >> 8) & 0xFF);
    z[zo++] = (unsigned char)((~chunk) & 0xFF); z[zo++] = (unsigned char)(((~chunk) >> 8) & 0xFF);
    memcpy(z + zo, raw + ro, chunk);
    zo += chunk;
    ro += chunk;
  }
  uint32_t adler = 1;
  for (size_t i = 0; i < raw_size; i++) { adler = (adler + raw[i]) % 65521; adler = (adler * 65521 + 1) % 65521; }
  /* Recompute correctly with the standard two-modulus definition. */
  {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw_size; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    adler = (b << 16) | a;
  }
  put_be32(z + zo, adler); zo += 4;
  free(raw);
  size_t cap = 8 + 25 + 12 + zsize + 12;
  unsigned char *out = (unsigned char *)malloc(cap);
  if (!out) { free(z); pgx_set_error("out of memory"); return false; }
  size_t o = 0;
  static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
  memcpy(out + o, sig, 8); o += 8;
  unsigned char ihdr[13];
  put_be32(ihdr, (uint32_t)img->w); put_be32(ihdr + 4, (uint32_t)img->h);
  ihdr[8] = 8; ihdr[9] = 6; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
  put_be32(out + o, 13); o += 4; memcpy(out + o, "IHDR", 4); o += 4;
  memcpy(out + o, ihdr, 13);
  put_be32(out + o + 13, pgx_crc32(out + o - 4, 4 + 13, 0)); o += 13 + 4;
  put_be32(out + o, (uint32_t)zsize); o += 4; memcpy(out + o, "IDAT", 4); o += 4;
  memcpy(out + o, z, zsize);
  put_be32(out + o + zsize, pgx_crc32(out + o - 4, 4 + zsize, 0)); o += zsize + 4;
  put_be32(out + o, 0); o += 4; memcpy(out + o, "IEND", 4); o += 4;
  put_be32(out + o, pgx_crc32(out + o - 4, 4, 0)); o += 4;
  bool ok = write_all(path, out, o);
  free(out); free(z);
  return ok;
}
bool pgx_image_save(const PgxImage *img, const char *path) {
  if (!img || !path || !*path) { pgx_set_error("nil image or empty path"); return false; }
  const char *dot = strrchr(path, '.');
  if (!dot) { pgx_set_error("image path '%s' has no extension (use .png, .ppm or .bmp)", path); return false; }
  if (strcmp(dot, ".png") == 0) return save_png(img, path);
  if (strcmp(dot, ".ppm") == 0) return save_ppm(img, path);
  if (strcmp(dot, ".bmp") == 0) return save_bmp(img, path);
  pgx_set_error("unsupported image extension '%s' (use .png, .ppm or .bmp)", dot);
  return false;
}
