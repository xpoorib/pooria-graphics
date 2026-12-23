/* Direct C tests for the POORIA Graphics software core.
 * No VM involved: compile with
 *   gcc -std=c11 -Wall -Wextra -Werror -O1 -g tests/c/test_pgx.c \
 *       native/pgx_*.c -lm -o /tmp/test_pgx
 * and run it. Every check aborts with a message on failure. */
#include "../../native/pgx.h"
#include "../../native/pgx_internal.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int failures = 0;
#define CHECK(cond, msg) do { \
  if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); failures++; } \
} while (0)
#define CHECK_PIXEL(img, x, y, expect, msg) do { \
  pgx_color got_ = pgx_image_get_pixel((img), (x), (y)); \
  if (got_ != (expect)) { printf("FAIL %s:%d: %s: pixel (%d,%d) = 0x%08X, expected 0x%08X\n", \
      __FILE__, __LINE__, msg, (x), (y), got_, (unsigned)(expect)); failures++; } \
} while (0)

static void test_colors(void) {
  CHECK(pgx_red(0x11223344u) == 0x11 && pgx_green(0x11223344u) == 0x22 &&
        pgx_blue(0x11223344u) == 0x33 && pgx_alpha(0x11223344u) == 0x44, "colour channels");
  CHECK(pgx_color_mix(0x000000FFu, 0xFFFFFFFFu, 0.5) == 0x808080FFu, "mix halfway rounds");
  CHECK(pgx_hsv(0.0, 1.0, 1.0) == 0xFF0000FFu, "hsv red");
  CHECK(pgx_hsv(120.0, 1.0, 1.0) == 0x00FF00FFu, "hsv green");
  CHECK(pgx_hsv(240.0, 1.0, 1.0) == 0x0000FFFFu, "hsv blue");
  pgx_color over = pgx_blend(PGX_BLEND_OVER, 0xFF000080u, 0x0000FFFFu);
  CHECK(pgx_red(over) > 120 && pgx_blue(over) < 135 && pgx_alpha(over) == 255, "source-over blends");
  CHECK(pgx_blend(PGX_BLEND_REPLACE, 0x11223344u, 0xFFFFFFFFu) == 0x11223344u, "replace");
  int mode; CHECK(pgx_blend_mode_by_name("multiply", &mode) && mode == PGX_BLEND_MULTIPLY, "blend name");
  CHECK(!pgx_backend_is_available("opengl"), "opengl is not available in 0.1.0");
  CHECK(pgx_backend_is_available("software"), "software backend available");
  CHECK(pgx_backend_count() == 1 && strcmp(pgx_backend_name(0), "software") == 0, "exactly one backend");
}

static void test_image_ops(void) {
  PgxImage *img = pgx_image_new(4, 2, 0x102030FFu);
  CHECK(img != NULL, "image created");
  CHECK_PIXEL(img, 3, 1, 0x102030FFu, "fill on create");
  CHECK(pgx_image_set_pixel(img, 1, 0, 0xFFFFFFFFu), "set pixel");
  CHECK_PIXEL(img, 1, 0, 0xFFFFFFFFu, "set pixel visible");
  CHECK(!pgx_image_set_pixel(img, 4, 0, 0u), "out-of-range set pixel rejected");
  CHECK(pgx_image_grayscale(img), "grayscale");
  CHECK_PIXEL(img, 0, 0, 0x1D1D1DFFu, "grayscale luminance of 0x102030");
  CHECK(pgx_image_invert(img), "invert");
  CHECK_PIXEL(img, 0, 0, 0xE2E2E2FFu, "invert after grayscale");
  CHECK(pgx_image_flip_h(img), "flip h");
  CHECK_PIXEL(img, 3, 0, 0xE2E2E2FFu, "flip moves pixels");
  PgxImage *crop = pgx_image_crop(img, 1, 0, 2, 2);
  CHECK(crop && crop->w == 2 && crop->h == 2, "crop size");
  CHECK(!pgx_image_crop(img, 3, 0, 2, 1), "crop outside rejected");
  PgxImage *big = pgx_image_resize(img, 8, 4, PGX_FILTER_NEAREST);
  CHECK(big && big->w == 8 && big->h == 4, "resize nearest size");
  CHECK_PIXEL(big, 0, 0, pgx_image_get_pixel(img, 0, 0), "nearest resize keeps corner");
  PgxImage *smooth = pgx_image_resize(img, 8, 4, PGX_FILTER_BILINEAR);
  CHECK(smooth && smooth->w == 8, "resize bilinear");
  int hist[256];
  CHECK(pgx_image_histogram(img, hist), "histogram");
  long total = 0; for (int i = 0; i < 256; i++) total += hist[i];
  CHECK(total == 8, "histogram counts every pixel");
  PgxImage *blur = pgx_image_new(3, 3, 0x000000FFu);
  pgx_image_set_pixel(blur, 1, 1, 0xFFFFFFFFu);
  CHECK(pgx_image_box_blur(blur, 1), "box blur");
  CHECK(pgx_red(pgx_image_get_pixel(blur, 0, 0)) == 28, "box blur spreads centre");
  CHECK(!pgx_image_box_blur(blur, -1), "negative blur rejected");
  PgxImage *dst = pgx_image_new(2, 1, 0x000000FFu);
  PgxImage *src = pgx_image_new(2, 1, 0xFFFFFFFFu);
  CHECK(pgx_image_blend(dst, src, 0.5), "image blend");
  CHECK(pgx_red(pgx_image_get_pixel(dst, 0, 0)) == 128, "image blend alpha");
  pgx_image_free(img); pgx_image_free(crop); pgx_image_free(big); pgx_image_free(smooth);
  pgx_image_free(blur); pgx_image_free(dst); pgx_image_free(src);
}

static void test_canvas_2d(void) {
  PgxCanvas *cv = pgx_canvas_new(16, 12, 0);
  CHECK(cv != NULL, "canvas created");
  CHECK(pgx_canvas_clear(cv, 0x000000FFu), "clear");
  CHECK_PIXEL(cv->img, 5, 5, 0x000000FFu, "clear fills");
  CHECK(pgx_canvas_rect(cv, 2, 2, 4, 3, 0xFF0000FFu), "rect");
  CHECK_PIXEL(cv->img, 2, 2, 0xFF0000FFu, "rect top-left");
  CHECK_PIXEL(cv->img, 5, 4, 0xFF0000FFu, "rect bottom-right interior");
  CHECK_PIXEL(cv->img, 6, 4, 0x000000FFu, "rect outside right edge");
  CHECK_PIXEL(cv->img, 2, 5, 0x000000FFu, "rect outside bottom edge");
  CHECK(pgx_canvas_rect_outline(cv, 10, 2, 4, 3, 0x00FF00FFu, 1.0f), "rect outline");
  CHECK(pgx_green(pgx_image_get_pixel(cv->img, 10, 2)) > 100 && pgx_red(pgx_image_get_pixel(cv->img, 10, 2)) == 0,
        "outline corner is blended green");
  CHECK_PIXEL(cv->img, 11, 3, 0x000000FFu, "outline interior empty");
  CHECK(pgx_canvas_circle(cv, 8, 8, 2.0f, 0x0000FFFFu), "circle");
  CHECK_PIXEL(cv->img, 8, 8, 0x0000FFFFu, "circle centre");
  CHECK_PIXEL(cv->img, 8, 9, 0x0000FFFFu, "circle bottom edge");
  CHECK_PIXEL(cv->img, 8, 11, 0x000000FFu, "circle outside");
  float tri[6] = {1, 10, 5, 10, 3, 7};
  CHECK(pgx_canvas_polygon(cv, tri, 3, 0xFFFF00FFu), "polygon");
  CHECK_PIXEL(cv->img, 3, 9, 0xFFFF00FFu, "triangle interior");
  CHECK_PIXEL(cv->img, 1, 7, 0x000000FFu, "triangle exterior");
  pgx_canvas_set_transform(cv, 1, 0, 0, 1, 5, 0);
  CHECK(pgx_canvas_rect(cv, 0, 0, 2, 2, 0xFFFF00FFu), "translated rect");
  CHECK_PIXEL(cv->img, 5, 0, 0xFFFF00FFu, "translation shifts drawing");
  pgx_canvas_identity(cv);
  CHECK(pgx_canvas_save(cv), "save");
  pgx_canvas_set_transform(cv, 2, 0, 0, 2, 0, 0);
  pgx_canvas_set_fill(cv, 0x00FFFFFFu);
  CHECK(pgx_canvas_restore(cv), "restore");
  CHECK(!pgx_canvas_restore(cv), "unbalanced restore rejected");
  CHECK(pgx_canvas_clip(cv, 0, 0, 4, 4), "clip");
  CHECK(pgx_canvas_rect(cv, 0, 0, 16, 12, 0xFF00FFFFu), "clipped rect");
  CHECK_PIXEL(cv->img, 3, 3, 0xFF00FFFFu, "inside clip drawn");
  CHECK_PIXEL(cv->img, 12, 6, 0x000000FFu, "outside clip untouched");
  pgx_canvas_reset_clip(cv);
  CHECK(pgx_canvas_line(cv, 0, 11, 15, 11, 0xFFFF00FFu, 2.0f), "line");
  CHECK_PIXEL(cv->img, 7, 11, 0xFFFF00FFu, "horizontal line drawn");
  double stops[2] = {0.0, 1.0};
  pgx_color cols[2] = {0x000000FFu, 0xFFFFFFFFu};
  CHECK(pgx_canvas_gradient_rect(cv, 0, 0, 16, 2, 0, 0, 15, 0, stops, cols, 2), "gradient");
  CHECK(pgx_red(pgx_image_get_pixel(cv->img, 0, 0)) < 40, "gradient dark at left");
  CHECK(pgx_red(pgx_image_get_pixel(cv->img, 15, 0)) > 200, "gradient bright at right");
  pgx_canvas_free(cv);
}

static void test_canvas_blit_and_text(void) {
  PgxImage *src = pgx_image_new(2, 2, 0xFFFFFFFFu);
  pgx_image_set_pixel(src, 0, 0, 0xFF0000FFu);
  pgx_image_set_pixel(src, 1, 0, 0x00FF00FFu);
  pgx_image_set_pixel(src, 0, 1, 0x0000FFFFu);
  pgx_image_set_pixel(src, 1, 1, 0xFFFF00FFu);
  PgxCanvas *cv = pgx_canvas_new(8, 4, 0);
  CHECK(pgx_canvas_clear(cv, 0x000000FFu), "blit clear");
  CHECK(pgx_canvas_draw_image_stretched(cv, src, 0, 0, 4, 4, PGX_FILTER_NEAREST, 0, 0xFFFFFFFFu), "nearest blit");
  CHECK_PIXEL(cv->img, 0, 0, 0xFF0000FFu, "blit top-left quadrant");
  CHECK_PIXEL(cv->img, 3, 0, 0x00FF00FFu, "blit top-right quadrant");
  CHECK_PIXEL(cv->img, 0, 3, 0x0000FFFFu, "blit bottom-left quadrant");
  CHECK_PIXEL(cv->img, 3, 3, 0xFFFF00FFu, "blit bottom-right quadrant");
  CHECK(!pgx_canvas_draw_image(cv, src, 0, 0, 1, 1, 1, 1, 2, 2, PGX_FILTER_NEAREST, 0, 0xFFFFFFFFu),
        "out-of-range blit source rejected");
  CHECK(pgx_font_has('A') && pgx_font_has('z') && pgx_font_has('5') && !pgx_font_has(0x3A9), "font coverage");
  double w = pgx_font_text_width("AB", 14.0);
  CHECK(w > 0.0 && fabs(w - 2 * 6.0 * 14.0 / 7.0) < 1e-9, "text width is two advances");
  CHECK(pgx_canvas_text(cv, "H", 0, 0, 14.0, 0xFFFF00FFu, PGX_ALIGN_LEFT, 1.0f), "draw text");
  CHECK(pgx_canvas_pixel(cv, 0, 1) != 0x000000FFu || pgx_canvas_pixel(cv, 0, 7) != 0x000000FFu,
        "text strokes touch the canvas");
  pgx_image_free(src);
  pgx_canvas_free(cv);
}

static void test_shaders(void) {
  PgxImage *in = pgx_image_new(4, 1, 0x000000FFu);
  pgx_image_set_pixel(in, 0, 0, 0xFF0000FFu);
  pgx_image_set_pixel(in, 1, 0, 0x00FF00FFu);
  pgx_image_set_pixel(in, 2, 0, 0x0000FFFFu);
  pgx_image_set_pixel(in, 3, 0, 0xFFFFFFFFu);
  PgxImage *out = pgx_image_new(4, 1, 0);
  PgxShader *inv = pgx_shader_compile("invert");
  CHECK(inv != NULL, "builtin invert compiles");
  CHECK(pgx_shader_apply(in, out, inv, 0.0), "invert applies");
  CHECK_PIXEL(out, 0, 0, 0x00FFFFFFu, "invert red");
  CHECK_PIXEL(out, 3, 0, 0x000000FFu, "invert white");
  pgx_shader_free(inv);
  PgxShader *gray = pgx_shader_compile("grayscale");
  CHECK(pgx_shader_apply(in, out, gray, 0.0), "grayscale applies");
  CHECK(pgx_red(pgx_image_get_pixel(out, 0, 0)) == pgx_green(pgx_image_get_pixel(out, 0, 0)) &&
        pgx_green(pgx_image_get_pixel(out, 0, 0)) == pgx_blue(pgx_image_get_pixel(out, 0, 0)),
        "grayscale equal channels");
  pgx_shader_free(gray);
  PgxShader *id = pgx_shader_compile("color");
  CHECK(id && pgx_shader_apply(in, out, id, 0.0), "identity expression");
  CHECK_PIXEL(out, 1, 0, 0x00FF00FFu, "identity preserves pixel");
  pgx_shader_free(id);
  PgxShader *wave = pgx_shader_compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 6.2831 + time)), color.a)");
  CHECK(wave != NULL, "custom shader compiles");
  CHECK(pgx_shader_set_uniform(wave, "u_gain", 2.0), "set uniform");
  CHECK(pgx_shader_apply(in, out, wave, 0.0), "custom shader applies");
  PgxShader *bad = pgx_shader_compile("vec4(color.rgb * frobnicate(1.0))");
  CHECK(bad == NULL && pgx_last_error()[0] != '\0', "unknown function rejected at compile");
  PgxShader *bad2 = pgx_shader_compile("vec4(color.rgb");
  CHECK(bad2 == NULL, "unbalanced shader rejected");
  pgx_shader_free(wave);
  PgxImage *small = pgx_image_new(2, 1, 0);
  PgxShader *inv2 = pgx_shader_compile("invert");
  CHECK(!pgx_shader_apply(in, small, inv2, 0.0), "size mismatch rejected");
  pgx_shader_free(inv2);
  pgx_image_free(in); pgx_image_free(out); pgx_image_free(small);
}

static void test_3d(void) {
  /* Identity view; perspective looking down -z, fov 90deg => aspect 1. */
  double view[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
  /* f=1 (90 deg, aspect 1), near 1, far 10: clip_z = -11/9 z - 20/9 w,
     clip_w = -z (OpenGL-style perspective). */
  double proj[16] = {1,0,0,0, 0,1,0,0, 0,0,-11.0/9.0,-20.0/9.0, 0,0,-1,0};
  /* Triangle in z=-2 plane: NDC x,y in [-0.5, 0.5] roughly. */
  double pos[9] = {-1,-1,-2, 1,-1,-2, 0,1,-2};
  double nrm[9] = {0,0,1, 0,0,1, 0,0,1};
  PgxCanvas *cv = pgx_canvas_new(16, 16, 1);
  CHECK(pgx_canvas_clear(cv, 0x000000FFu), "3d clear");
  PgxLight lights[1] = {{0, {0, 0, 1}, 0xFFFFFFFFu, 1.0}};
  CHECK(pgx_render_mesh(cv, pos, 3, nrm, NULL, 0, view, proj, 0xFF0000FFu, 1.0, 0.0, 0, 0, lights, 1), "render triangle");
  CHECK_PIXEL(cv->img, 8, 8, 0xFF0000FFu, "lit triangle centre is red");
  CHECK_PIXEL(cv->img, 1, 1, 0x000000FFu, "outside triangle stays background");
  /* Reversed winding: culling on skips it, culling off draws it. */
  double rev_pos[9] = {-1,-1,-2, 0,1,-2, 1,-1,-2};
  PgxCanvas *cv2 = pgx_canvas_new(16, 16, 1);
  pgx_canvas_clear(cv2, 0x000000FFu);
  CHECK(pgx_render_mesh(cv2, rev_pos, 3, nrm, NULL, 0, view, proj, 0xFF0000FFu, 1.0, 0.0, 0, 1, lights, 1), "culled render returns ok");
  CHECK_PIXEL(cv2->img, 8, 8, 0x000000FFu, "reversed triangle is culled");
  PgxCanvas *cv3 = pgx_canvas_new(16, 16, 0);
  pgx_canvas_clear(cv3, 0x000000FFu);
  CHECK(pgx_render_mesh(cv3, rev_pos, 3, nrm, NULL, 0, view, proj, 0xFF0000FFu, 1.0, 0.0, 1, 0, lights, 1), "wireframe render");
  CHECK(pgx_canvas_pixel(cv3, 8, 4) != 0x000000FFu && pgx_canvas_pixel(cv3, 8, 12) != 0x000000FFu,
        "wireframe draws the apex and base edges");
  /* Depth: near quad drawn after far quad still wins (depth test). */
  double quad[12] = {-3,-3,-4, 3,-3,-4, 3,3,-4, -3,3,-4};
  int quad_idx[6] = {0, 1, 2, 0, 2, 3};
  PgxCanvas *cv4 = pgx_canvas_new(16, 16, 1);
  pgx_canvas_clear(cv4, 0x000000FFu);
  double far_n[12] = {0,0,1, 0,0,1, 0,0,1, 0,0,1};
  CHECK(pgx_render_mesh(cv4, quad, 4, far_n, quad_idx, 6, view, proj, 0x00FF00FFu, 1.0, 0.0, 0, 0, lights, 1), "far quad");
  double near_pos[12] = {-1,-1,-1.5, 1,-1,-1.5, 1,1,-1.5, -1,1,-1.5};
  CHECK(pgx_render_mesh(cv4, near_pos, 4, far_n, quad_idx, 6, view, proj, 0xFF0000FFu, 1.0, 0.0, 0, 0, lights, 1), "near quad");
  CHECK_PIXEL(cv4->img, 8, 8, 0xFF0000FFu, "near quad wins the depth test");
  CHECK_PIXEL(cv4->img, 2, 2, 0x00FF00FFu, "far quad still visible outside near quad");
  pgx_canvas_free(cv); pgx_canvas_free(cv2); pgx_canvas_free(cv3); pgx_canvas_free(cv4);
}

static void test_io(void) {
  PgxImage *img = pgx_image_new(3, 2, 0x000000FFu);
  pgx_image_set_pixel(img, 0, 0, 0xFF0000FFu);
  pgx_image_set_pixel(img, 2, 1, 0x00FF00FFu);
  CHECK(pgx_image_save(img, "/tmp/pgx_test.ppm"), "save ppm");
  PgxImage *back = pgx_image_load("/tmp/pgx_test.ppm");
  CHECK(back && back->w == 3 && back->h == 2, "load ppm size");
  if (back) {
    CHECK_PIXEL(back, 0, 0, 0xFF0000FFu, "ppm roundtrip red");
    CHECK_PIXEL(back, 2, 1, 0x00FF00FFu, "ppm roundtrip green");
    pgx_image_free(back);
  }
  CHECK(pgx_image_save(img, "/tmp/pgx_test.bmp"), "save bmp");
  back = pgx_image_load("/tmp/pgx_test.bmp");
  CHECK(back != NULL, "load bmp");
  if (back) {
    CHECK_PIXEL(back, 0, 0, 0xFF0000FFu, "bmp roundtrip red");
    CHECK_PIXEL(back, 2, 1, 0x00FF00FFu, "bmp roundtrip green");
    pgx_image_free(back);
  }
  CHECK(pgx_image_save(img, "/tmp/pgx_test.png"), "save png");
  CHECK(!pgx_image_load("/tmp/pgx_test.png"), "png decode is explicitly unsupported");
  CHECK(strstr(pgx_last_error(), "PNG") != NULL, "png decode error names the format");
  CHECK(!pgx_image_save(img, "/tmp/pgx_test.gif"), "unsupported extension rejected");
  CHECK(!pgx_image_load("/tmp/does-not-exist.ppm"), "missing file rejected");
  pgx_image_free(img);
}

int main(void) {
  test_colors();
  test_image_ops();
  test_canvas_2d();
  test_canvas_blit_and_text();
  test_shaders();
  test_3d();
  test_io();
  if (failures) {
    printf("%d check(s) FAILED\n", failures);
    return 1;
  }
  printf("pgx core ok\n");
  return 0;
}
