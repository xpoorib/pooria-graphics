#ifndef PGX_INTERNAL_H
#define PGX_INTERNAL_H
#include "pgx.h"
/* Internal helpers shared by the rasterizer, font and 3D modules.
 * Not part of the public API; tests use pgx.h only. */
void pgx_cv_refresh_inverse(PgxCanvas *cv);
void pgx_cv_transform_point(const PgxCanvas *cv, float x, float y, float *ox, float *oy);
void pgx_cv_inverse_point(const PgxCanvas *cv, float x, float y, float *ox, float *oy);
/* Blend `src` into the device pixel, honouring the clip rect. Returns
 * true when the pixel was inside the canvas and clip. */
bool pgx_cv_write_pixel(PgxCanvas *cv, int x, int y, pgx_color src);
/* Device-space segment with distance-based coverage. */
void pgx_cv_line_device(PgxCanvas *cv, float x1, float y1, float x2, float y2,
                        pgx_color c, float width);
/* Scanline even-odd fill of a device-space polygon. */
void pgx_cv_fill_polygon_device(PgxCanvas *cv, const float *pts, int n, pgx_color c);
#endif
