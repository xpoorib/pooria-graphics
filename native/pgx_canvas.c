#include "pgx.h"
#include "pgx_internal.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---- transform plumbing ------------------------------------------------- */
void pgx_cv_refresh_inverse(PgxCanvas *cv) {
  float a = cv->m[0], b = cv->m[1], c = cv->m[2], d = cv->m[3];
  float det = a * d - b * c;
  if (fabsf(det) < 1e-12f) {
    cv->inv[0] = cv->inv[1] = cv->inv[2] = cv->inv[3] = cv->inv[4] = cv->inv[5] = 0.0f;
    return;
  }
  float ia = d / det, ib = -b / det, ic = -c / det, id = a / det;
  float e = cv->m[4], f = cv->m[5];
  cv->inv[0] = ia; cv->inv[1] = ib; cv->inv[2] = ic; cv->inv[3] = id;
  cv->inv[4] = -(ia * e + ic * f);
  cv->inv[5] = -(ib * e + id * f);
}
void pgx_cv_transform_point(const PgxCanvas *cv, float x, float y, float *ox, float *oy) {
  *ox = cv->m[0] * x + cv->m[2] * y + cv->m[4];
  *oy = cv->m[1] * x + cv->m[3] * y + cv->m[5];
}
void pgx_cv_inverse_point(const PgxCanvas *cv, float x, float y, float *ox, float *oy) {
  *ox = cv->inv[0] * x + cv->inv[2] * y + cv->inv[4];
  *oy = cv->inv[1] * x + cv->inv[3] * y + cv->inv[5];
}
static bool in_clip(const PgxCanvas *cv, int x, int y) {
  if (!cv->has_clip) return true;
  return x >= cv->clip_x && y >= cv->clip_y && x < cv->clip_x + cv->clip_w && y < cv->clip_y + cv->clip_h;
}
bool pgx_cv_write_pixel(PgxCanvas *cv, int x, int y, pgx_color src) {
  if (x < 0 || y < 0 || x >= cv->img->w || y >= cv->img->h || !in_clip(cv, x, y)) return false;
  cv->img->px[(size_t)y * cv->img->w + x] =
      pgx_blend(cv->blend, src, cv->img->px[(size_t)y * cv->img->w + x]);
  return true;
}
static void fill_pixel_cov(PgxCanvas *cv, int x, int y, pgx_color src, double coverage) {
  if (coverage <= 0.0) return;
  if (coverage > 1.0) coverage = 1.0;
  if (x < 0 || y < 0 || x >= cv->img->w || y >= cv->img->h || !in_clip(cv, x, y)) return;
  int a = (int)(pgx_alpha(src) * coverage + 0.5);
  if (a <= 0) return;
  pgx_color s = pgx_rgba(pgx_red(src), pgx_green(src), pgx_blue(src), a);
  cv->img->px[(size_t)y * cv->img->w + x] =
      pgx_blend(cv->blend, s, cv->img->px[(size_t)y * cv->img->w + x]);
  pgx_stats_note_pixels(1);
}

static double dist_point_segment(double px, double py, double x1, double y1, double x2, double y2) {
  double dx = x2 - x1, dy = y2 - y1;
  double len2 = dx * dx + dy * dy;
  double t = len2 > 0.0 ? ((px - x1) * dx + (py - y1) * dy) / len2 : 0.0;
  if (t < 0.0) t = 0.0;
  if (t > 1.0) t = 1.0;
  double cx = x1 + t * dx, cy = y1 + t * dy;
  return sqrt((px - cx) * (px - cx) + (py - cy) * (py - cy));
}
void pgx_cv_line_device(PgxCanvas *cv, float x1, float y1, float x2, float y2,
                        pgx_color c, float width) {
  if (width <= 0.0f) { pgx_set_error("line width %g is not positive", (double)width); return; }
  float r = width / 2.0f;
  float dx = x2 - x1, dy = y2 - y1;
  /* Iterate only a band around the segment: stepping along the
   * dominant axis and spanning r+1 pixels perpendicular to it.
   * Iterating the whole bounding box is O(w*h) for diagonal lines. */
  if (fabsf(dy) >= fabsf(dx)) {
    int y0 = (int)floorf(fminf(y1, y2) - r - 1.0f), y1i = (int)ceilf(fmaxf(y1, y2) + r + 1.0f);
    if (y0 < 0) y0 = 0;
    if (y1i >= cv->img->h) y1i = cv->img->h - 1;
    for (int y = y0; y <= y1i; y++) {
      float xc = dy == 0.0f ? x1 : x1 + (y + 0.5f - y1) * dx / dy;
      int x0 = (int)floorf(xc - r - 1.0f), x1i2 = (int)ceilf(xc + r + 1.0f);
      if (x0 < 0) x0 = 0;
      if (x1i2 >= cv->img->w) x1i2 = cv->img->w - 1;
      for (int x = x0; x <= x1i2; x++) {
        double d = dist_point_segment(x + 0.5, y + 0.5, x1, y1, x2, y2);
        fill_pixel_cov(cv, x, y, c, (double)(r + 0.5f) - d);
      }
    }
  } else {
    int x0 = (int)floorf(fminf(x1, x2) - r - 1.0f), x1i = (int)ceilf(fmaxf(x1, x2) + r + 1.0f);
    if (x0 < 0) x0 = 0;
    if (x1i >= cv->img->w) x1i = cv->img->w - 1;
    for (int x = x0; x <= x1i; x++) {
      float yc = dx == 0.0f ? y1 : y1 + (x + 0.5f - x1) * dy / dx;
      int y0 = (int)floorf(yc - r - 1.0f), y1i2 = (int)ceilf(yc + r + 1.0f);
      if (y0 < 0) y0 = 0;
      if (y1i2 >= cv->img->h) y1i2 = cv->img->h - 1;
      for (int y = y0; y <= y1i2; y++) {
        double d = dist_point_segment(x + 0.5, y + 0.5, x1, y1, x2, y2);
        fill_pixel_cov(cv, x, y, c, (double)(r + 0.5f) - d);
      }
    }
  }
}
static int cmp_double(const void *a, const void *b) {
  double da = *(const double *)a, db = *(const double *)b;
  return da < db ? -1 : (da > db ? 1 : 0);
}
void pgx_cv_fill_polygon_device(PgxCanvas *cv, const float *pts, int n, pgx_color c) {
  if (n < 3) return;
  float miny = pts[1], maxy = pts[1];
  for (int i = 1; i < n * 2; i += 2) {
    if (pts[i] < miny) miny = pts[i];
    if (pts[i] > maxy) maxy = pts[i];
  }
  int y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
  if (y0 < 0) y0 = 0;
  if (y1 >= cv->img->h) y1 = cv->img->h - 1;
  double *xs = (double *)malloc(sizeof(double) * (size_t)n);
  if (!xs) { pgx_set_error("out of memory"); return; }
  for (int y = y0; y <= y1; y++) {
    double yc = y + 0.5;
    int cnt = 0;
    for (int i = 0; i < n; i++) {
      int j = (i + 1) % n;
      float xa = pts[i * 2], ya = pts[i * 2 + 1], xb = pts[j * 2], yb = pts[j * 2 + 1];
      if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya))
        xs[cnt++] = xa + (yc - ya) * (xb - xa) / (yb - ya);
    }
    qsort(xs, (size_t)cnt, sizeof(double), cmp_double);
    for (int k = 0; k + 1 < cnt; k += 2) {
      int xa = (int)ceil(xs[k] - 0.5), xb = (int)ceil(xs[k + 1] - 0.5) - 1;
      if (xa < 0) xa = 0;
      if (xb >= cv->img->w) xb = cv->img->w - 1;
      for (int x = xa; x <= xb; x++) fill_pixel_cov(cv, x, y, c, 1.0);
    }
  }
  free(xs);
}

/* ---- lifecycle / state ---------------------------------------------------- */
PgxCanvas *pgx_canvas_new(int w, int h, int depth) {
  PgxImage *img = pgx_image_new(w, h, 0);
  if (!img) return NULL;
  PgxCanvas *cv = (PgxCanvas *)calloc(1, sizeof *cv);
  if (!cv) { pgx_image_free(img); pgx_set_error("out of memory"); return NULL; }
  cv->img = img;
  cv->m[0] = 1; cv->m[3] = 1;
  pgx_cv_refresh_inverse(cv);
  cv->blend = PGX_BLEND_OVER;
  cv->fill = 0xFFFFFFFFu;
  cv->stroke = 0xFFFFFFFFu;
  cv->line_width = 1.0f;
  cv->depth_on = depth != 0;
  if (cv->depth_on) {
    cv->depth = (float *)malloc((size_t)w * (size_t)h * sizeof *cv->depth);
    if (!cv->depth) { pgx_canvas_free(cv); pgx_set_error("out of memory"); return NULL; }
    for (long i = 0; i < (long)w * h; i++) cv->depth[i] = 1.0f;
  }
  return cv;
}
void pgx_canvas_free(PgxCanvas *cv) {
  if (cv) { pgx_image_free(cv->img); free(cv->depth); free(cv); }
}
PgxImage *pgx_canvas_to_image(const PgxCanvas *cv) {
  return cv ? pgx_image_clone(cv->img) : NULL;
}
bool pgx_canvas_save(PgxCanvas *cv) {
  if (!cv) { pgx_set_error("nil canvas"); return false; }
  if (cv->save_depth >= PGX_MAX_SAVE_DEPTH) {
    pgx_set_error("canvas save depth %d exceeded", PGX_MAX_SAVE_DEPTH);
    return false;
  }
  PgxCanvasState *st = &cv->stack[cv->save_depth++];
  memcpy(st->m, cv->m, sizeof st->m);
  st->has_clip = cv->has_clip;
  st->clip_x = cv->clip_x; st->clip_y = cv->clip_y;
  st->clip_w = cv->clip_w; st->clip_h = cv->clip_h;
  st->blend = cv->blend; st->fill = cv->fill; st->stroke = cv->stroke;
  st->line_width = cv->line_width;
  return true;
}
bool pgx_canvas_restore(PgxCanvas *cv) {
  if (!cv) { pgx_set_error("nil canvas"); return false; }
  if (cv->save_depth <= 0) { pgx_set_error("canvas restore without a matching save"); return false; }
  PgxCanvasState *st = &cv->stack[--cv->save_depth];
  memcpy(cv->m, st->m, sizeof cv->m);
  cv->has_clip = st->has_clip;
  cv->clip_x = st->clip_x; cv->clip_y = st->clip_y;
  cv->clip_w = st->clip_w; cv->clip_h = st->clip_h;
  cv->blend = st->blend; cv->fill = st->fill; cv->stroke = st->stroke;
  cv->line_width = st->line_width;
  pgx_cv_refresh_inverse(cv);
  return true;
}
void pgx_canvas_set_transform(PgxCanvas *cv, float a, float b, float c, float d, float e, float f) {
  cv->m[0] = a; cv->m[1] = b; cv->m[2] = c; cv->m[3] = d; cv->m[4] = e; cv->m[5] = f;
  pgx_cv_refresh_inverse(cv);
}
void pgx_canvas_identity(PgxCanvas *cv) { pgx_canvas_set_transform(cv, 1, 0, 0, 1, 0, 0); }
static void post_multiply(PgxCanvas *cv, float a, float b, float c, float d, float e, float f) {
  float m0 = cv->m[0], m1 = cv->m[1], m2 = cv->m[2], m3 = cv->m[3];
  cv->m[0] = m0 * a + m2 * b;
  cv->m[1] = m1 * a + m3 * b;
  cv->m[2] = m0 * c + m2 * d;
  cv->m[3] = m1 * c + m3 * d;
  cv->m[4] = m0 * e + m2 * f + cv->m[4];
  cv->m[5] = m1 * e + m3 * f + cv->m[5];
  pgx_cv_refresh_inverse(cv);
}
void pgx_canvas_translate(PgxCanvas *cv, float x, float y) { post_multiply(cv, 1, 0, 0, 1, x, y); }
void pgx_canvas_scale(PgxCanvas *cv, float sx, float sy) { post_multiply(cv, sx, 0, 0, sy, 0, 0); }
void pgx_canvas_rotate(PgxCanvas *cv, float degrees) {
  float rad = degrees * 3.141592653589793f / 180.0f;
  float co = cosf(rad), si = sinf(rad);
  post_multiply(cv, co, -si, si, co, 0, 0); /* clockwise in y-down space */
}
void pgx_canvas_set_fill(PgxCanvas *cv, pgx_color c) { cv->fill = c; }
void pgx_canvas_set_stroke(PgxCanvas *cv, pgx_color c) { cv->stroke = c; }
void pgx_canvas_set_line_width(PgxCanvas *cv, float w) { cv->line_width = w; }
void pgx_canvas_set_blend(PgxCanvas *cv, int mode) {
  if (mode < 0 || mode >= PGX_BLEND_COUNT) mode = PGX_BLEND_OVER;
  cv->blend = mode;
}
bool pgx_canvas_clip(PgxCanvas *cv, float x, float y, float w, float h) {
  if (w <= 0.0f || h <= 0.0f) { pgx_set_error("clip rect %gx%g is empty", (double)w, (double)h); return false; }
  float x0, y0, x1, y1;
  pgx_cv_transform_point(cv, x, y, &x0, &y0);
  pgx_cv_transform_point(cv, x + w, y + h, &x1, &y1);
  int nx = (int)floorf(fminf(x0, x1)), ny = (int)floorf(fminf(y0, y1));
  int nw = (int)ceilf(fmaxf(x0, x1)) - nx, nh = (int)ceilf(fmaxf(y0, y1)) - ny;
  if (!cv->has_clip) {
    cv->has_clip = 1; cv->clip_x = nx; cv->clip_y = ny; cv->clip_w = nw; cv->clip_h = nh;
  } else {
    int ix = nx > cv->clip_x ? nx : cv->clip_x;
    int iy = ny > cv->clip_y ? ny : cv->clip_y;
    int rx = nx + nw < cv->clip_x + cv->clip_w ? nx + nw : cv->clip_x + cv->clip_w;
    int ry = ny + nh < cv->clip_y + cv->clip_h ? ny + nh : cv->clip_y + cv->clip_h;
    if (rx <= ix || ry <= iy) {
      pgx_set_error("clip rect does not intersect the current clip");
      cv->has_clip = 1; cv->clip_x = ix; cv->clip_y = iy; cv->clip_w = 0; cv->clip_h = 0;
      return false;
    }
    cv->clip_x = ix; cv->clip_y = iy; cv->clip_w = rx - ix; cv->clip_h = ry - iy;
  }
  return true;
}
void pgx_canvas_reset_clip(PgxCanvas *cv) { cv->has_clip = 0; }

/* ---- basic drawing --------------------------------------------------------- */
static bool need_canvas(const PgxCanvas *cv) {
  if (!cv) { pgx_set_error("nil canvas"); return false; }
  return true;
}
bool pgx_canvas_clear(PgxCanvas *cv, pgx_color c) {
  if (!need_canvas(cv)) return false;
  for (long i = 0; i < (long)cv->img->w * cv->img->h; i++) cv->img->px[i] = c;
  if (cv->depth_on)
    for (long i = 0; i < (long)cv->img->w * cv->img->h; i++) cv->depth[i] = 1.0f;
  return true;
}
bool pgx_canvas_point(PgxCanvas *cv, float x, float y, pgx_color c) {
  if (!need_canvas(cv)) return false;
  float dx, dy;
  pgx_cv_transform_point(cv, x, y, &dx, &dy);
  pgx_cv_write_pixel(cv, (int)floorf(dx), (int)floorf(dy), c);
  return true;
}
bool pgx_canvas_line(PgxCanvas *cv, float x1, float y1, float x2, float y2, pgx_color c, float width) {
  if (!need_canvas(cv)) return false;
  float ax, ay, bx, by;
  pgx_cv_transform_point(cv, x1, y1, &ax, &ay);
  pgx_cv_transform_point(cv, x2, y2, &bx, &by);
  pgx_cv_line_device(cv, ax, ay, bx, by, c, width);
  return true;
}
static float *transformed_poly(const PgxCanvas *cv, const float *pts, int n) {
  float *out = (float *)malloc((size_t)n * 2 * sizeof *out);
  if (!out) { pgx_set_error("out of memory"); return NULL; }
  for (int i = 0; i < n; i++) pgx_cv_transform_point(cv, pts[i * 2], pts[i * 2 + 1], &out[i * 2], &out[i * 2 + 1]);
  return out;
}
static bool fill_user_poly(PgxCanvas *cv, const float *pts, int n, pgx_color c) {
  if (n < 3) { pgx_set_error("polygon needs at least 3 points, got %d", n); return false; }
  float *dev = transformed_poly(cv, pts, n);
  if (!dev) return false;
  pgx_cv_fill_polygon_device(cv, dev, n, c);
  free(dev);
  return true;
}
bool pgx_canvas_rect(PgxCanvas *cv, float x, float y, float w, float h, pgx_color c) {
  if (!need_canvas(cv)) return false;
  if (w <= 0.0f || h <= 0.0f) { pgx_set_error("rect %gx%g is empty", (double)w, (double)h); return false; }
  float pts[8] = {x, y, x + w, y, x + w, y + h, x, y + h};
  return fill_user_poly(cv, pts, 4, c);
}
static void outline_user_poly(PgxCanvas *cv, const float *pts, int n, pgx_color c, float width, int close) {
  for (int i = 0; i < n - 1; i++) {
    float ax, ay, bx, by;
    pgx_cv_transform_point(cv, pts[i * 2], pts[i * 2 + 1], &ax, &ay);
    pgx_cv_transform_point(cv, pts[i * 2 + 2], pts[i * 2 + 3], &bx, &by);
    pgx_cv_line_device(cv, ax, ay, bx, by, c, width);
  }
  if (close && n > 2) {
    float ax, ay, bx, by;
    pgx_cv_transform_point(cv, pts[(n - 1) * 2], pts[(n - 1) * 2 + 1], &ax, &ay);
    pgx_cv_transform_point(cv, pts[0], pts[1], &bx, &by);
    pgx_cv_line_device(cv, ax, ay, bx, by, c, width);
  }
}
bool pgx_canvas_rect_outline(PgxCanvas *cv, float x, float y, float w, float h, pgx_color c, float width) {
  if (!need_canvas(cv)) return false;
  if (w <= 0.0f || h <= 0.0f || width <= 0.0f) { pgx_set_error("rect outline has an empty rect or width"); return false; }
  float pts[8] = {x, y, x + w, y, x + w, y + h, x, y + h};
  outline_user_poly(cv, pts, 4, c, width, 1);
  return true;
}
static int ellipse_points(float cx, float cy, float rx, float ry, float *out, int maxn) {
  int n = maxn < 8 ? 8 : maxn;
  for (int i = 0; i < n; i++) {
    float a = (float)(2.0 * 3.141592653589793 * i / n);
    out[i * 2] = cx + rx * cosf(a);
    out[i * 2 + 1] = cy + ry * sinf(a);
  }
  return n;
}
bool pgx_canvas_ellipse(PgxCanvas *cv, float cx, float cy, float rx, float ry, pgx_color c) {
  if (!need_canvas(cv)) return false;
  if (rx <= 0.0f || ry <= 0.0f) { pgx_set_error("ellipse radii must be positive"); return false; }
  float pts[96];
  int n = ellipse_points(cx, cy, rx, ry, pts, 48);
  return fill_user_poly(cv, pts, n, c);
}
bool pgx_canvas_ellipse_outline(PgxCanvas *cv, float cx, float cy, float rx, float ry, pgx_color c, float width) {
  if (!need_canvas(cv)) return false;
  if (rx <= 0.0f || ry <= 0.0f || width <= 0.0f) { pgx_set_error("ellipse outline has bad radii or width"); return false; }
  float pts[96];
  int n = ellipse_points(cx, cy, rx, ry, pts, 48);
  outline_user_poly(cv, pts, n, c, width, 1);
  return true;
}
bool pgx_canvas_circle(PgxCanvas *cv, float cx, float cy, float r, pgx_color c) {
  return pgx_canvas_ellipse(cv, cx, cy, r, r, c);
}
bool pgx_canvas_circle_outline(PgxCanvas *cv, float cx, float cy, float r, pgx_color c, float width) {
  return pgx_canvas_ellipse_outline(cv, cx, cy, r, r, c, width);
}
bool pgx_canvas_triangle(PgxCanvas *cv, float x1, float y1, float x2, float y2, float x3, float y3, pgx_color c) {
  float pts[6] = {x1, y1, x2, y2, x3, y3};
  return fill_user_poly(cv, pts, 3, c);
}
bool pgx_canvas_polygon(PgxCanvas *cv, const float *pts, int n, pgx_color c) {
  if (!need_canvas(cv)) return false;
  return fill_user_poly(cv, pts, n, c);
}
bool pgx_canvas_polyline(PgxCanvas *cv, const float *pts, int n, pgx_color c, float width, int close) {
  if (!need_canvas(cv)) return false;
  if (n < 2 || width <= 0.0f) { pgx_set_error("polyline needs at least 2 points and a positive width"); return false; }
  outline_user_poly(cv, pts, n, c, width, close != 0);
  return true;
}
static float *round_rect_points(float x, float y, float w, float h, float radius, int *out_n) {
  if (radius > w / 2.0f) radius = w / 2.0f;
  if (radius > h / 2.0f) radius = h / 2.0f;
  if (radius < 0.0f) radius = 0.0f;
  int seg = 6;
  int n = 4 * seg;
  float *pts = (float *)malloc((size_t)n * 2 * sizeof *pts);
  if (!pts) { pgx_set_error("out of memory"); return NULL; }
  int k = 0;
  /* corners: TR, BR, BL, TL in y-down space */
  static const float centers[4][2] = {{0, 0}, {0, 0}, {0, 0}, {0, 0}};
  (void)centers;
  struct { float cx, cy, a0; } corners[4] = {
      {x + w - radius, y + radius, -1.5707963f},
      {x + w - radius, y + h - radius, 0.0f},
      {x + radius, y + h - radius, 1.5707963f},
      {x + radius, y + radius, 3.1415926f}};
  for (int ci = 0; ci < 4; ci++)
    for (int i = 0; i < seg; i++) {
      float a = corners[ci].a0 + (3.1415926f / 2.0f) * (float)i / (float)(seg - 1);
      pts[k * 2] = corners[ci].cx + radius * cosf(a);
      pts[k * 2 + 1] = corners[ci].cy + radius * sinf(a);
      k++;
    }
  *out_n = n;
  return pts;
}
bool pgx_canvas_rect_round(PgxCanvas *cv, float x, float y, float w, float h, float radius, pgx_color c) {
  if (!need_canvas(cv)) return false;
  if (w <= 0.0f || h <= 0.0f || radius < 0.0f) { pgx_set_error("rounded rect has an empty rect or negative radius"); return false; }
  int n;
  float *pts = round_rect_points(x, y, w, h, radius, &n);
  if (!pts) return false;
  bool ok = fill_user_poly(cv, pts, n, c);
  free(pts);
  return ok;
}
bool pgx_canvas_rect_round_outline(PgxCanvas *cv, float x, float y, float w, float h, float radius, pgx_color c, float width) {
  if (!need_canvas(cv)) return false;
  if (w <= 0.0f || h <= 0.0f || radius < 0.0f || width <= 0.0f) { pgx_set_error("rounded rect outline has bad arguments"); return false; }
  int n;
  float *pts = round_rect_points(x, y, w, h, radius, &n);
  if (!pts) return false;
  outline_user_poly(cv, pts, n, c, width, 1);
  free(pts);
  return true;
}
/* ---- gradients ------------------------------------------------------------- */
static pgx_color gradient_color_at(const double *stops, const pgx_color *colors, int n, double t) {
  if (t <= stops[0]) return colors[0];
  if (t >= stops[n - 1]) return colors[n - 1];
  for (int i = 1; i < n; i++)
    if (t <= stops[i]) {
      double span = stops[i] - stops[i - 1];
      double local = span > 0.0 ? (t - stops[i - 1]) / span : 0.0;
      return pgx_color_mix(colors[i - 1], colors[i], local);
    }
  return colors[n - 1];
}
bool pgx_canvas_gradient_rect(PgxCanvas *cv, float x, float y, float w, float h,
                              float gx1, float gy1, float gx2, float gy2,
                              const double *stops, const pgx_color *colors, int n) {
  if (!need_canvas(cv)) return false;
  if (w <= 0.0f || h <= 0.0f || n < 2 || !stops || !colors) {
    pgx_set_error("gradient rect needs a positive rect and at least 2 stops");
    return false;
  }
  if (gx1 == gx2 && gy1 == gy2) { pgx_set_error("gradient axis has zero length"); return false; }
  for (int i = 1; i < n; i++)
    if (stops[i] < stops[i - 1]) { pgx_set_error("gradient stops must be sorted"); return false; }
  float ax, ay, bx, by;
  pgx_cv_transform_point(cv, x, y, &ax, &ay);
  pgx_cv_transform_point(cv, x + w, y + h, &bx, &by);
  int x0 = (int)floorf(fminf(ax, bx)), x1 = (int)ceilf(fmaxf(ax, bx)) - 1;
  int y0 = (int)floorf(fminf(ay, by)), y1 = (int)ceilf(fmaxf(ay, by)) - 1;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 >= cv->img->w) x1 = cv->img->w - 1;
  if (y1 >= cv->img->h) y1 = cv->img->h - 1;
  double vx = gx2 - gx1, vy = gy2 - gy1;
  double len2 = vx * vx + vy * vy;
  for (int py = y0; py <= y1; py++)
    for (int px = x0; px <= x1; px++) {
      float ux, uy;
      pgx_cv_inverse_point(cv, px + 0.5f, py + 0.5f, &ux, &uy);
      if (ux < x || ux >= x + w || uy < y || uy >= y + h) continue;
      double t = ((ux - gx1) * vx + (uy - gy1) * vy) / len2;
      if (t < 0.0) t = 0.0;
      if (t > 1.0) t = 1.0;
      fill_pixel_cov(cv, px, py, gradient_color_at(stops, colors, n, t), 1.0);
    }
  return true;
}
/* ---- image blitting --------------------------------------------------------- */
static pgx_color sample_image(const PgxImage *src, double sx, double sy, int filter, int repeat) {
  if (filter == PGX_FILTER_BILINEAR) {
    int x0 = (int)floor(sx), y0 = (int)floor(sy);
    double fx = sx - x0, fy = sy - y0;
    int x1 = x0 + 1, y1 = y0 + 1;
    if (repeat) {
      x0 = ((x0 % src->w) + src->w) % src->w;
      x1 = ((x1 % src->w) + src->w) % src->w;
      y0 = ((y0 % src->h) + src->h) % src->h;
      y1 = ((y1 % src->h) + src->h) % src->h;
    } else {
      if (x0 < 0) { x0 = 0; x1 = 1; fx = 0.0; }
      if (y0 < 0) { y0 = 0; y1 = 1; fy = 0.0; }
      if (x0 >= src->w) { x0 = src->w - 1; x1 = src->w - 1; }
      if (y0 >= src->h) { y0 = src->h - 1; y1 = src->h - 1; }
      if (x1 >= src->w) x1 = src->w - 1;
      if (y1 >= src->h) y1 = src->h - 1;
    }
    pgx_color c00 = src->px[(size_t)y0 * src->w + x0], c10 = src->px[(size_t)y0 * src->w + x1];
    pgx_color c01 = src->px[(size_t)y1 * src->w + x0], c11 = src->px[(size_t)y1 * src->w + x1];
    double wr = (1 - fx) * (1 - fy), xr = fx * (1 - fy), yr = (1 - fx) * fy, zr = fx * fy;
    return pgx_rgba(
        (int)(pgx_red(c00) * wr + pgx_red(c10) * xr + pgx_red(c01) * yr + pgx_red(c11) * zr + 0.5),
        (int)(pgx_green(c00) * wr + pgx_green(c10) * xr + pgx_green(c01) * yr + pgx_green(c11) * zr + 0.5),
        (int)(pgx_blue(c00) * wr + pgx_blue(c10) * xr + pgx_blue(c01) * yr + pgx_blue(c11) * zr + 0.5),
        (int)(pgx_alpha(c00) * wr + pgx_alpha(c10) * xr + pgx_alpha(c01) * yr + pgx_alpha(c11) * zr + 0.5));
  }
  int x = (int)floor(sx), y = (int)floor(sy);
  if (repeat) {
    x = ((x % src->w) + src->w) % src->w;
    y = ((y % src->h) + src->h) % src->h;
  } else {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= src->w) x = src->w - 1;
    if (y >= src->h) y = src->h - 1;
  }
  return src->px[(size_t)y * src->w + x];
}
bool pgx_canvas_draw_image(PgxCanvas *cv, const PgxImage *src,
                           float dx, float dy, float dw, float dh,
                           float sx, float sy, float sw, float sh,
                           int filter, int repeat, pgx_color tint) {
  if (!need_canvas(cv)) return false;
  if (!src) { pgx_set_error("nil source image"); return false; }
  if (dw <= 0.0f || dh <= 0.0f || sw <= 0.0f || sh <= 0.0f ||
      sx < 0.0f || sy < 0.0f || sx + sw > src->w || sy + sh > src->h) {
    pgx_set_error("draw_image source or destination rect is out of range");
    return false;
  }
  if (filter != PGX_FILTER_BILINEAR) filter = PGX_FILTER_NEAREST;
  float ax, ay, bx, by;
  pgx_cv_transform_point(cv, dx, dy, &ax, &ay);
  pgx_cv_transform_point(cv, dx + dw, dy + dh, &bx, &by);
  int x0 = (int)floorf(fminf(ax, bx)), x1 = (int)ceilf(fmaxf(ax, bx)) - 1;
  int y0 = (int)floorf(fminf(ay, by)), y1 = (int)ceilf(fmaxf(ay, by)) - 1;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 >= cv->img->w) x1 = cv->img->w - 1;
  if (y1 >= cv->img->h) y1 = cv->img->h - 1;
  double xs = (double)sw / dw, ys = (double)sh / dh;
  for (int py = y0; py <= y1; py++)
    for (int px = x0; px <= x1; px++) {
      float ux, uy;
      pgx_cv_inverse_point(cv, px + 0.5f, py + 0.5f, &ux, &uy);
      if (ux < dx || ux >= dx + dw || uy < dy || uy >= dy + dh) continue;
      double tx = (ux - dx) * xs, ty = (uy - dy) * ys;
      pgx_color c = sample_image(src, sx + tx, sy + ty, filter, repeat != 0);
      if (tint != 0xFFFFFFFFu) {
        c = pgx_rgba(pgx_red(c) * pgx_red(tint) / 255, pgx_green(c) * pgx_green(tint) / 255,
                     pgx_blue(c) * pgx_blue(tint) / 255,
                     pgx_alpha(c) * pgx_alpha(tint) / 255);
      }
      fill_pixel_cov(cv, px, py, c, 1.0);
    }
  return true;
}
bool pgx_canvas_draw_image_stretched(PgxCanvas *cv, const PgxImage *src,
                                     float dx, float dy, float dw, float dh,
                                     int filter, int repeat, pgx_color tint) {
  if (!src) { pgx_set_error("nil source image"); return false; }
  return pgx_canvas_draw_image(cv, src, dx, dy, dw, dh, 0, 0, src->w, src->h, filter, repeat, tint);
}
pgx_color pgx_canvas_pixel(const PgxCanvas *cv, int x, int y) {
  if (!cv) return 0;
  return pgx_image_get_pixel(cv->img, x, y);
}
bool pgx_canvas_depth_test(PgxCanvas *cv, int x, int y, float z) {
  if (!cv || !cv->depth_on || x < 0 || y < 0 || x >= cv->img->w || y >= cv->img->h) return false;
  if (z < cv->depth[(size_t)y * cv->img->w + x]) {
    cv->depth[(size_t)y * cv->img->w + x] = z;
    return true;
  }
  return false;
}
