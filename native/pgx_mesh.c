#include "pgx.h"
#include "pgx_internal.h"
#include <math.h>
#include <stdlib.h>

/* Software 3D pipeline. Matrices are 4x4, row-major, column-vector
 * convention: out = M * v. Projection is OpenGL-style (clip z in
 * [-w, w], NDC y up, NDC z in [-1, 1]). The viewport maps NDC y-up to
 * device y-down, and depth (NDC z + 1) / 2 with smaller nearer.
 * Rendering uses the canvas clip rect and, when the canvas has a
 * depth buffer, per-pixel depth testing. The canvas user transform
 * is ignored: render in device space.
 *
 * Front faces are counter-clockwise in NDC (right-handed world).
 * After the y-flip to device space they have negative signed area;
 * backface culling skips triangles with non-negative device area. */

static void mat_mul_vec(const double *m, const double v[4], double out[4]) {
  for (int r = 0; r < 4; r++)
    out[r] = m[r * 4] * v[0] + m[r * 4 + 1] * v[1] + m[r * 4 + 2] * v[2] + m[r * 4 + 3] * v[3];
}
static void mat_mul(const double *a, const double *b, double out[16]) {
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      double s = 0.0;
      for (int k = 0; k < 4; k++) s += a[r * 4 + k] * b[k * 4 + c];
      out[r * 4 + c] = s;
    }
}
static double clamp01(double v) { return v < 0.0 ? 0.0 : v > 1.0 ? 1.0 : v; }
static int clamp_byte(double v) {
  if (v < 0.0) return 0;
  if (v > 1.0) return 255;
  return (int)(v * 255.0 + 0.5);
}

typedef struct {
  double sx, sy, depth, inv_w;
  double nx, ny, nz;
} ScreenVert;

static pgx_color shade_color(const double *n, const PgxLight *lights, int nlights,
                             pgx_color material, double diffuse, double ambient,
                             const double *world_pos) {
  double mr = pgx_red(material) / 255.0, mg = pgx_green(material) / 255.0, mb = pgx_blue(material) / 255.0;
  double nl = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
  double nx = nl > 0.0 ? n[0] / nl : 0.0, ny = nl > 0.0 ? n[1] / nl : 0.0, nz = nl > 0.0 ? n[2] / nl : 0.0;
  double r = mr * ambient, g = mg * ambient, b = mb * ambient;
  for (int i = 0; i < nlights; i++) {
    double lx, ly, lz;
    if (lights[i].kind == 1) {
      lx = lights[i].v[0] - world_pos[0];
      ly = lights[i].v[1] - world_pos[1];
      lz = lights[i].v[2] - world_pos[2];
      double d = sqrt(lx * lx + ly * ly + lz * lz);
      if (d < 1e-9) continue;
      lx /= d; ly /= d; lz /= d;
    } else {
      lx = lights[i].v[0]; ly = lights[i].v[1]; lz = lights[i].v[2];
      double d = sqrt(lx * lx + ly * ly + lz * lz);
      if (d < 1e-9) continue;
      lx /= d; ly /= d; lz /= d;
    }
    double diff = clamp01(nx * lx + ny * ly + nz * lz) * diffuse * lights[i].intensity;
    r += mr * pgx_red(lights[i].color) / 255.0 * diff;
    g += mg * pgx_green(lights[i].color) / 255.0 * diff;
    b += mb * pgx_blue(lights[i].color) / 255.0 * diff;
  }
  return pgx_rgba(clamp_byte(r), clamp_byte(g), clamp_byte(b), pgx_alpha(material));
}

bool pgx_render_mesh(PgxCanvas *cv, const double *positions, int nverts,
                     const double *normals, const int *indices, int nindices,
                     const double *view, const double *proj,
                     pgx_color material, double diffuse, double ambient,
                     int wireframe, int cull_backface,
                     const PgxLight *lights, int nlights) {
  if (!cv || !positions || !view || !proj) { pgx_set_error("nil canvas, positions, view or projection"); return false; }
  if (nverts < 3) { pgx_set_error("mesh needs at least 3 vertices, got %d", nverts); return false; }
  if (normals && nverts * 3 > 0 && !normals) { pgx_set_error("nil normals"); return false; }
  if (nindices < 0 || nindices % 3 != 0) { pgx_set_error("index count %d is not a multiple of 3", nindices); return false; }
  if (indices && nindices > 0)
    for (int i = 0; i < nindices; i++)
      if (indices[i] < 0 || indices[i] >= nverts) {
        pgx_set_error("mesh index %d is outside %d vertices", indices[i], nverts);
        return false;
      }
  if (nlights < 0) { pgx_set_error("light count %d is negative", nlights); return false; }

  double vp[16];
  mat_mul(proj, view, vp);

  int ntri = nindices > 0 ? nindices / 3 : nverts / 3;
  if (ntri <= 0) { pgx_set_error("mesh has no triangles"); return false; }

  for (int t = 0; t < ntri; t++) {
    int idx[3];
    if (indices) {
      idx[0] = indices[t * 3]; idx[1] = indices[t * 3 + 1]; idx[2] = indices[t * 3 + 2];
    } else {
      idx[0] = t * 3; idx[1] = t * 3 + 1; idx[2] = t * 3 + 2;
    }
    double world[3][3];
    double nrm[3][3];
    for (int k = 0; k < 3; k++) {
      world[k][0] = positions[idx[k] * 3];
      world[k][1] = positions[idx[k] * 3 + 1];
      world[k][2] = positions[idx[k] * 3 + 2];
      if (normals) {
        nrm[k][0] = normals[idx[k] * 3];
        nrm[k][1] = normals[idx[k] * 3 + 1];
        nrm[k][2] = normals[idx[k] * 3 + 2];
      } else {
        double ux = world[1][0] - world[0][0], uy = world[1][1] - world[0][1], uz = world[1][2] - world[0][2];
        double vx = world[2][0] - world[0][0], vy = world[2][1] - world[0][1], vz = world[2][2] - world[0][2];
        nrm[k][0] = uy * vz - uz * vy;
        nrm[k][1] = uz * vx - ux * vz;
        nrm[k][2] = ux * vy - uy * vx;
      }
    }
    ScreenVert sv[3];
    int behind = 0;
    for (int k = 0; k < 3; k++) {
      double in[4] = {world[k][0], world[k][1], world[k][2], 1.0};
      double clip[4];
      mat_mul_vec(vp, in, clip);
      if (clip[3] <= 1e-9) { behind = 1; break; }
      double nx = clip[0] / clip[3], ny = clip[1] / clip[3], nz = clip[2] / clip[3];
      sv[k].sx = (nx * 0.5 + 0.5) * cv->img->w;
      sv[k].sy = (0.5 - ny * 0.5) * cv->img->h;
      sv[k].depth = (nz + 1.0) * 0.5;
      sv[k].inv_w = 1.0 / clip[3];
      sv[k].nx = nrm[k][0]; sv[k].ny = nrm[k][1]; sv[k].nz = nrm[k][2];
    }
    if (behind) continue;
    double area2 = (sv[1].sx - sv[0].sx) * (sv[2].sy - sv[0].sy) -
                   (sv[2].sx - sv[0].sx) * (sv[1].sy - sv[0].sy);
    if (cull_backface && area2 >= 0.0) continue;

    if (wireframe) {
      for (int k = 0; k < 3; k++) {
        int j = (k + 1) % 3;
        pgx_cv_line_device(cv, (float)sv[k].sx, (float)sv[k].sy,
                            (float)sv[j].sx, (float)sv[j].sy, material, 1.0f);
      }
      continue;
    }
    /* Flat shading uses the face normal and the first vertex position;
     * vertex normals are Gouraud-interpolated with perspective-correct
     * barycentric weights. */
    double denom = (sv[1].sy - sv[2].sy) * (sv[0].sx - sv[2].sx) +
                   (sv[2].sx - sv[1].sx) * (sv[0].sy - sv[2].sy);
    if (fabs(denom) < 1e-12) continue;
    int x0 = (int)floor(fmin(sv[0].sx, fmin(sv[1].sx, sv[2].sx)));
    int x1 = (int)ceil(fmax(sv[0].sx, fmax(sv[1].sx, sv[2].sx)));
    int y0 = (int)floor(fmin(sv[0].sy, fmin(sv[1].sy, sv[2].sy)));
    int y1 = (int)ceil(fmax(sv[0].sy, fmax(sv[1].sy, sv[2].sy)));
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= cv->img->w) x1 = cv->img->w - 1;
    if (y1 >= cv->img->h) y1 = cv->img->h - 1;
    for (int y = y0; y <= y1; y++)
      for (int x = x0; x <= x1; x++) {
        double px = x + 0.5, py = y + 0.5;
        double w0 = ((sv[1].sy - sv[2].sy) * (px - sv[2].sx) + (sv[2].sx - sv[1].sx) * (py - sv[2].sy)) / denom;
        double w1 = ((sv[2].sy - sv[0].sy) * (px - sv[2].sx) + (sv[0].sx - sv[2].sx) * (py - sv[2].sy)) / denom;
        double w2 = 1.0 - w0 - w1;
        if (w0 < -1e-9 || w1 < -1e-9 || w2 < -1e-9) continue;
        if (cv->depth_on) {
          /* Perspective-correct depth via inv_w interpolation. */
          double iw = w0 * sv[0].inv_w + w1 * sv[1].inv_w + w2 * sv[2].inv_w;
          double z = iw > 1e-12 ? (w0 * sv[0].depth * sv[0].inv_w + w1 * sv[1].depth * sv[1].inv_w +
                                   w2 * sv[2].depth * sv[2].inv_w) / iw : 0.0;
          if (!pgx_canvas_depth_test(cv, x, y, (float)z)) continue;
        }
        double ix = w0 * sv[0].inv_w + w1 * sv[1].inv_w + w2 * sv[2].inv_w;
        double wx = 0.0, wy = 0.0, wz = 0.0, nx = 0.0, ny = 0.0, nz = 0.0;
        if (ix > 1e-12) {
          wx = (w0 * world[0][0] * sv[0].inv_w + w1 * world[1][0] * sv[1].inv_w + w2 * world[2][0] * sv[2].inv_w) / ix;
          wy = (w0 * world[0][1] * sv[0].inv_w + w1 * world[1][1] * sv[1].inv_w + w2 * world[2][1] * sv[2].inv_w) / ix;
          wz = (w0 * world[0][2] * sv[0].inv_w + w1 * world[1][2] * sv[1].inv_w + w2 * world[2][2] * sv[2].inv_w) / ix;
          nx = (w0 * sv[0].nx * sv[0].inv_w + w1 * sv[1].nx * sv[1].inv_w + w2 * sv[2].nx * sv[2].inv_w) / ix;
          ny = (w0 * sv[0].ny * sv[0].inv_w + w1 * sv[1].ny * sv[1].inv_w + w2 * sv[2].ny * sv[2].inv_w) / ix;
          nz = (w0 * sv[0].nz * sv[0].inv_w + w1 * sv[1].nz * sv[1].inv_w + w2 * sv[2].nz * sv[2].inv_w) / ix;
        }
        double wp[3] = {wx, wy, wz};
        double nn[3] = {nx, ny, nz};
        pgx_color c = shade_color(nn, lights, nlights, material, diffuse, ambient, wp);
        pgx_cv_write_pixel(cv, x, y, c);
      }
  }
  return true;
}
