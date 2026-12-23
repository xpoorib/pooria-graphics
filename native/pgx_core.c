#include "pgx.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- error reporting ---------------------------------------------------- */
static char last_error_buf[256];
const char *pgx_last_error(void) { return last_error_buf; }
void pgx_clear_error(void) { last_error_buf[0] = '\0'; }
void pgx_set_error(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(last_error_buf, sizeof last_error_buf, fmt, ap);
  va_end(ap);
}

/* ---- colours ------------------------------------------------------------ */
static int clamp255(double v) {
  if (v <= 0.0) return 0;
  if (v >= 255.0) return 255;
  return (int)(v + 0.5);
}
pgx_color pgx_rgba(int r, int g, int b, int a) {
  return ((pgx_color)(r & 0xFF) << 24) | ((pgx_color)(g & 0xFF) << 16) |
         ((pgx_color)(b & 0xFF) << 8) | (pgx_color)(a & 0xFF);
}
pgx_color pgx_rgb(int r, int g, int b) { return pgx_rgba(r, g, b, 255); }
int pgx_red(pgx_color c) { return (int)(c >> 24) & 0xFF; }
int pgx_green(pgx_color c) { return (int)(c >> 16) & 0xFF; }
int pgx_blue(pgx_color c) { return (int)(c >> 8) & 0xFF; }
int pgx_alpha(pgx_color c) { return (int)c & 0xFF; }

pgx_color pgx_color_mix(pgx_color from, pgx_color to, double t) {
  if (t <= 0.0) return from;
  if (t >= 1.0) return to;
  return pgx_rgba(clamp255(pgx_red(from) + (pgx_red(to) - pgx_red(from)) * t),
                  clamp255(pgx_green(from) + (pgx_green(to) - pgx_green(from)) * t),
                  clamp255(pgx_blue(from) + (pgx_blue(to) - pgx_blue(from)) * t),
                  clamp255(pgx_alpha(from) + (pgx_alpha(to) - pgx_alpha(from)) * t));
}
pgx_color pgx_color_fade(pgx_color c, double alpha) {
  return pgx_rgba(pgx_red(c), pgx_green(c), pgx_blue(c),
                  clamp255((pgx_alpha(c) / 255.0) * alpha * 255.0));
}
pgx_color pgx_hsv(double h, double s, double v) {
  double h6 = fmod(h, 360.0);
  if (h6 < 0.0) h6 += 360.0;
  if (s < 0.0) s = 0.0;
  if (s > 1.0) s = 1.0;
  if (v < 0.0) v = 0.0;
  if (v > 1.0) v = 1.0;
  double c = v * s;
  double x = c * (1.0 - fabs(fmod(h6 / 60.0, 2.0) - 1.0));
  double m = v - c;
  double r, g, b;
  if (h6 < 60.0) { r = c; g = x; b = 0.0; }
  else if (h6 < 120.0) { r = x; g = c; b = 0.0; }
  else if (h6 < 180.0) { r = 0.0; g = c; b = x; }
  else if (h6 < 240.0) { r = 0.0; g = x; b = c; }
  else if (h6 < 300.0) { r = x; g = 0.0; b = c; }
  else { r = c; g = 0.0; b = x; }
  return pgx_rgba(clamp255((r + m) * 255.0), clamp255((g + m) * 255.0),
                  clamp255((b + m) * 255.0), 255);
}

pgx_color pgx_blend(int mode, pgx_color src, pgx_color dst) {
  int sr = pgx_red(src), sg = pgx_green(src), sb = pgx_blue(src), sa = pgx_alpha(src);
  int dr = pgx_red(dst), dg = pgx_green(dst), db = pgx_blue(dst), da = pgx_alpha(dst);
  switch (mode) {
    case PGX_BLEND_REPLACE: return src;
    case PGX_BLEND_ADD:
      return pgx_rgba(clamp255(sr + dr), clamp255(sg + dg), clamp255(sb + db),
                      clamp255(sa + da - (sa * da) / 255));
    case PGX_BLEND_MULTIPLY:
      return pgx_rgba(clamp255(sr * dr / 255), clamp255(sg * dg / 255), clamp255(sb * db / 255),
                      clamp255(sa + da - (sa * da) / 255));
    case PGX_BLEND_SCREEN:
      return pgx_rgba(clamp255(255 - (255 - sr) * (255 - dr) / 255),
                      clamp255(255 - (255 - sg) * (255 - dg) / 255),
                      clamp255(255 - (255 - sb) * (255 - db) / 255),
                      clamp255(sa + da - (sa * da) / 255));
    case PGX_BLEND_OVER:
    default: {
      /* Porter-Duff source-over, premultiply-free, rounded. */
      double a = sa / 255.0;
      double oa = a + (da / 255.0) * (1.0 - a);
      if (oa <= 0.0) return 0;
      return pgx_rgba(clamp255((sr * a + dr * (da / 255.0) * (1.0 - a)) / oa),
                      clamp255((sg * a + dg * (da / 255.0) * (1.0 - a)) / oa),
                      clamp255((sb * a + db * (da / 255.0) * (1.0 - a)) / oa),
                      clamp255(oa * 255.0));
    }
  }
}

bool pgx_blend_mode_by_name(const char *name, int *out) {
  static const char *names[] = {"over", "replace", "add", "multiply", "screen", NULL};
  if (!name || !out) return false;
  for (int i = 0; names[i]; i++)
    if (strcmp(name, names[i]) == 0) { *out = i; return true; }
  return false;
}
const char *pgx_blend_mode_name(int mode) {
  static const char *names[] = {"over", "replace", "add", "multiply", "screen", NULL};
  return (mode >= 0 && mode < PGX_BLEND_COUNT) ? names[mode] : "over";
}

/* ---- statistics ----------------------------------------------------------- */
static PgxStats stats;
PgxStats pgx_stats_get(void) { return stats; }
void pgx_stats_reset(void) { memset(&stats, 0, sizeof stats); }
void pgx_stats_note_pixels(long long n) { stats.pixels += n; }

/* ---- backend registry ------------------------------------------------------ */
#define PGX_CAP_2D 0x1u
#define PGX_CAP_3D 0x2u
#define PGX_CAP_SHADERS 0x4u
#define PGX_CAP_OFFSCREEN 0x8u
#define PGX_CAP_IMAGE_IO 0x10u
#define PGX_CAP_DEPTH 0x20u
static const struct { const char *name; uint32_t caps; } backends[] = {
  {"software", PGX_CAP_2D | PGX_CAP_3D | PGX_CAP_SHADERS | PGX_CAP_OFFSCREEN | PGX_CAP_IMAGE_IO | PGX_CAP_DEPTH},
};
int pgx_backend_count(void) { return (int)(sizeof backends / sizeof backends[0]); }
const char *pgx_backend_name(int i) {
  return (i >= 0 && i < pgx_backend_count()) ? backends[i].name : NULL;
}
bool pgx_backend_is_available(const char *name) {
  for (int i = 0; i < pgx_backend_count(); i++)
    if (strcmp(name, backends[i].name) == 0) return true;
  return false;
}
bool pgx_backend_capabilities(const char *name, uint32_t *out) {
  for (int i = 0; i < pgx_backend_count(); i++)
    if (strcmp(name, backends[i].name) == 0) { if (out) *out = backends[i].caps; return true; }
  return false;
}
