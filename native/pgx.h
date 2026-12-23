#ifndef PGX_H
#define PGX_H
/* POORIA Graphics — native core.
 *
 * This layer has NO dependency on the POORIA VM. It is a software
 * rasterizer (the only backend implemented in 0.1.0) plus CPU image,
 * shader and 3D-pipeline primitives. pgx_native.c is the only file
 * that talks to the VM; everything here is unit-tested directly by
 * tests/c/test_pgx.c.
 *
 * Coordinates: user space is y-down, origin at the top-left of the
 * target. Colours are packed uint32_t 0xRRGGBBAA, exactly like the
 * pooria-game Color module, so values move between frameworks
 * without conversion.
 *
 * Every fallible function returns false and records a message in
 * pgx_last_error(). The native binding turns that into a catchable
 * POORIA Error; the C tests assert on it directly.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PGX_VERSION "0.1.0"
#define PGX_MAX_DIM 16384
#define PGX_MAX_SAVE_DEPTH 16
#define PGX_MAX_UNIFORMS 16

typedef uint32_t pgx_color; /* 0xRRGGBBAA */

enum {
  PGX_BLEND_OVER = 0,
  PGX_BLEND_REPLACE,
  PGX_BLEND_ADD,
  PGX_BLEND_MULTIPLY,
  PGX_BLEND_SCREEN,
  PGX_BLEND_COUNT
};

enum { PGX_FILTER_NEAREST = 0, PGX_FILTER_BILINEAR, PGX_FILTER_COUNT };
enum { PGX_ALIGN_LEFT = 0, PGX_ALIGN_CENTER, PGX_ALIGN_RIGHT };

const char *pgx_last_error(void);
void pgx_clear_error(void);
void pgx_set_error(const char *fmt, ...);

/* ---- colours --------------------------------------------------------- */
pgx_color pgx_rgba(int r, int g, int b, int a);
pgx_color pgx_rgb(int r, int g, int b);
int pgx_red(pgx_color c);
int pgx_green(pgx_color c);
int pgx_blue(pgx_color c);
int pgx_alpha(pgx_color c);
pgx_color pgx_color_mix(pgx_color from, pgx_color to, double t);
pgx_color pgx_color_fade(pgx_color c, double alpha);
pgx_color pgx_hsv(double h, double s, double v);
pgx_color pgx_blend(int mode, pgx_color src, pgx_color dst);
bool pgx_blend_mode_by_name(const char *name, int *out);
const char *pgx_blend_mode_name(int mode);

/* ---- images ------------------------------------------------------------ */
typedef struct PgxImage {
  int w, h;
  pgx_color *px; /* w*h, row-major, y down */
} PgxImage;

PgxImage *pgx_image_new(int w, int h, pgx_color fill);
void pgx_image_free(PgxImage *img);
PgxImage *pgx_image_clone(const PgxImage *img);
bool pgx_image_set_pixel(PgxImage *img, int x, int y, pgx_color c);
pgx_color pgx_image_get_pixel(const PgxImage *img, int x, int y); /* 0x00000000 outside */
bool pgx_image_fill(PgxImage *img, pgx_color c);
bool pgx_image_invert(PgxImage *img);
bool pgx_image_grayscale(PgxImage *img);
bool pgx_image_threshold(PgxImage *img, int level); /* 0..255 -> black/white */
bool pgx_image_blend(PgxImage *dst, const PgxImage *src, double alpha); /* src over dst, alpha scales src alpha */
bool pgx_image_flip_h(PgxImage *img);
bool pgx_image_flip_v(PgxImage *img);
PgxImage *pgx_image_crop(const PgxImage *img, int x, int y, int w, int h);
PgxImage *pgx_image_resize(const PgxImage *img, int w, int h, int filter);
bool pgx_image_box_blur(PgxImage *img, int radius);
bool pgx_image_from_pixels(PgxImage *img, const pgx_color *px, int n);
bool pgx_image_histogram(const PgxImage *img, int out[256]); /* luminance 0..255 */

/* Image file I/O. Decoders: PPM (P6/P3), BMP (24/32-bit uncompressed).
 * Encoders: PPM P6, BMP 24-bit, PNG (RGBA, stored DEFLATE, no zlib
 * dependency). PNG *decoding* is not implemented: pgx_image_load
 * rejects .png with an explicit error instead of a wrong result. */
PgxImage *pgx_image_load(const char *path);
bool pgx_image_save(const PgxImage *img, const char *path);

/* ---- canvas (software render target) ----------------------------------- */
/* A canvas owns its pixel buffer and a drawing state: an affine
 * transform, an (intersected) clip rectangle, a blend mode, fill and
 * stroke colours and a line width. State can be saved/restored. */
typedef struct PgxCanvasState {
  float m[6];
  int has_clip, clip_x, clip_y, clip_w, clip_h;
  int blend;
  pgx_color fill, stroke;
  float line_width;
} PgxCanvasState;

typedef struct {
  PgxImage *img;
  float m[6];   /* user -> device: x' = a x + c y + e ; y' = b x + d y + f */
  float inv[6]; /* device -> user, refreshed whenever m changes */
  int has_clip;
  int clip_x, clip_y, clip_w, clip_h; /* device pixels, intersected */
  int blend;
  pgx_color fill, stroke;
  float line_width;
  int depth_on;
  float *depth; /* depth_on only, w*h, 0..1, smaller is nearer */
  int save_depth;
  struct PgxCanvasState stack[PGX_MAX_SAVE_DEPTH];
} PgxCanvas;

PgxCanvas *pgx_canvas_new(int w, int h, int depth);
void pgx_canvas_free(PgxCanvas *cv);
PgxImage *pgx_canvas_to_image(const PgxCanvas *cv); /* copy of the buffer */
bool pgx_canvas_save(PgxCanvas *cv);
bool pgx_canvas_restore(PgxCanvas *cv);
void pgx_canvas_set_transform(PgxCanvas *cv, float a, float b, float c, float d, float e, float f);
void pgx_canvas_identity(PgxCanvas *cv);
void pgx_canvas_translate(PgxCanvas *cv, float x, float y);
void pgx_canvas_scale(PgxCanvas *cv, float sx, float sy);
void pgx_canvas_rotate(PgxCanvas *cv, float degrees); /* clockwise, y-down */
void pgx_canvas_set_fill(PgxCanvas *cv, pgx_color c);
void pgx_canvas_set_stroke(PgxCanvas *cv, pgx_color c);
void pgx_canvas_set_line_width(PgxCanvas *cv, float w);
void pgx_canvas_set_blend(PgxCanvas *cv, int mode);
bool pgx_canvas_clip(PgxCanvas *cv, float x, float y, float w, float h); /* user space, intersected */
void pgx_canvas_reset_clip(PgxCanvas *cv);
bool pgx_canvas_clear(PgxCanvas *cv, pgx_color c);
bool pgx_canvas_point(PgxCanvas *cv, float x, float y, pgx_color c);
bool pgx_canvas_line(PgxCanvas *cv, float x1, float y1, float x2, float y2, pgx_color c, float width);
bool pgx_canvas_rect(PgxCanvas *cv, float x, float y, float w, float h, pgx_color c);
bool pgx_canvas_rect_outline(PgxCanvas *cv, float x, float y, float w, float h, pgx_color c, float width);
bool pgx_canvas_rect_round(PgxCanvas *cv, float x, float y, float w, float h, float radius, pgx_color c);
bool pgx_canvas_rect_round_outline(PgxCanvas *cv, float x, float y, float w, float h, float radius, pgx_color c, float width);
bool pgx_canvas_ellipse(PgxCanvas *cv, float cx, float cy, float rx, float ry, pgx_color c);
bool pgx_canvas_ellipse_outline(PgxCanvas *cv, float cx, float cy, float rx, float ry, pgx_color c, float width);
bool pgx_canvas_circle(PgxCanvas *cv, float cx, float cy, float r, pgx_color c);
bool pgx_canvas_circle_outline(PgxCanvas *cv, float cx, float cy, float r, pgx_color c, float width);
bool pgx_canvas_triangle(PgxCanvas *cv, float x1, float y1, float x2, float y2, float x3, float y3, pgx_color c);
bool pgx_canvas_polygon(PgxCanvas *cv, const float *pts, int n, pgx_color c);
bool pgx_canvas_polyline(PgxCanvas *cv, const float *pts, int n, pgx_color c, float width, int close);
/* Linear gradient fill of an axis-aligned (user-space) rect. stops are
 * parallel arrays of positions 0..1 and colours; sampled along the
 * gradient axis (x1,y1)->(x2,y2) in user space. */
bool pgx_canvas_gradient_rect(PgxCanvas *cv, float x, float y, float w, float h,
                              float gx1, float gy1, float gx2, float gy2,
                              const double *stops, const pgx_color *colors, int n);
bool pgx_canvas_draw_image(PgxCanvas *cv, const PgxImage *src,
                           float dx, float dy, float dw, float dh,
                           float sx, float sy, float sw, float sh,
                           int filter, int repeat, pgx_color tint);
bool pgx_canvas_draw_image_stretched(PgxCanvas *cv, const PgxImage *src,
                                     float dx, float dy, float dw, float dh,
                                     int filter, int repeat, pgx_color tint);
pgx_color pgx_canvas_pixel(const PgxCanvas *cv, int x, int y);
bool pgx_canvas_depth_test(PgxCanvas *cv, int x, int y, float z);

/* ---- vector font --------------------------------------------------------- */
/* Dependency-free stroke font covering printable ASCII. Glyphs live on a
 * 5x7 unit grid; the advance is 6 units. Text is drawn as strokes, so
 * it scales without a raster atlas. */
bool pgx_font_has(unsigned int cp);
double pgx_font_text_width(const char *utf8, double size);
bool pgx_canvas_text(PgxCanvas *cv, const char *utf8, float x, float y,
                     double size, pgx_color c, int align, float line_width);

/* ---- shaders ------------------------------------------------------------- */
/* Software pixel shaders. A shader is either a built-in effect
 * ("identity", "invert", "grayscale", "sepia", "threshold") or a
 * compiled expression over uv / color / time / u_* uniforms. */
typedef struct PgxShader PgxShader;
bool pgx_shader_is_builtin(const char *name);
PgxShader *pgx_shader_compile(const char *source); /* built-in name or expression */
void pgx_shader_free(PgxShader *sh);
bool pgx_shader_set_uniform(PgxShader *sh, const char *name, double value);
bool pgx_shader_apply(const PgxImage *in, PgxImage *out, const PgxShader *sh, double time);

/* ---- 3D (software pipeline) ---------------------------------------------- */
typedef struct {
  int kind; /* 0 = directional, 1 = point */
  double v[3]; /* direction (towards light) or position */
  pgx_color color;
  double intensity;
} PgxLight;

bool pgx_render_mesh(PgxCanvas *cv, const double *positions, int nverts,
                     const double *normals, /* NULL or 3*nverts */
                     const int *indices, int nindices, /* 0-based triangles; NULL = sequential */
                     const double *view, const double *proj, /* 4x4 row-major */
                     pgx_color material, double diffuse, double ambient,
                     int wireframe, int cull_backface,
                     const PgxLight *lights, int nlights);

/* ---- backends --------------------------------------------------------------- */
/* Only the software backend is implemented. pgx_backend_count() is the
 * single source of truth the POORIA layer reports; requesting any
 * other backend name is an error, never a silent fallback. */
int pgx_backend_count(void);
const char *pgx_backend_name(int index);
bool pgx_backend_is_available(const char *name);
bool pgx_backend_capabilities(const char *name, uint32_t *out);

/* ---- statistics ------------------------------------------------------------ */
typedef struct {
  long long draws;        /* drawing calls accepted */
  long long pixels;       /* fill_pixel calls (approximation of raster work) */
  long long blits;        /* image blits */
  long long shader_pixels;
  long long triangles;
  long long images;       /* live image handles (native layer updates) */
  long long canvases;
  long long shaders;
} PgxStats;

PgxStats pgx_stats_get(void);
void pgx_stats_reset(void);
void pgx_stats_note_pixels(long long n);

#endif
