/* POORIA Graphics — VM binding (the only file that sees the VM).
 *
 * Handles are generation-checked Int ids, exactly as in pooria-game:
 * reusing a disposed handle raises a catchable "handle" error instead
 * of touching freed memory. Every argument is validated here before
 * use; calls through Func values are not type-checked by the compiler. */
#include "pgx.h"
#include "pgx_native.h"
#include "value.h"
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- argument validation --------------------------------------------- */
static void pgx_fail(VM *vm, const char *kind, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  char buf[256];
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  vm_raise_msg(vm, kind, "%s", buf);
}
#define PGX_FN(name) static Value name(VM *vm, Value *a, int argc)

static double pgx_num(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_NUM) return a[i].n;
  if (a[i].tag == VAL_INT) return (double)a[i].i;
  pgx_fail(vm, "type", "argument %d must be a Num", i + 1);
  return 0.0;
}
static int64_t pgx_int(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_INT) return a[i].i;
  pgx_fail(vm, "type", "argument %d must be an Int", i + 1);
  return 0;
}
static bool pgx_bool(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_BOOL) return a[i].b;
  pgx_fail(vm, "type", "argument %d must be a Bool", i + 1);
  return false;
}
static const char *pgx_text(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_OBJ && a[i].o && a[i].o->kind == OBJ_STR) return ((Str *)a[i].o)->bytes;
  pgx_fail(vm, "type", "argument %d must be a Text", i + 1);
  return "";
}
static List *pgx_list(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_OBJ && a[i].o && a[i].o->kind == OBJ_LIST) return (List *)a[i].o;
  pgx_fail(vm, "type", "argument %d must be a List", i + 1);
  return NULL;
}
#define PGX_CHECK() do { if (vm->has_error) return val_nil(); } while (0)

static int pgx_filter_by_name(VM *vm, const char *name) {
  if (strcmp(name, "bilinear") == 0) return PGX_FILTER_BILINEAR;
  if (strcmp(name, "nearest") == 0) return PGX_FILTER_NEAREST;
  pgx_fail(vm, "value", "filter '%s' is not 'nearest' or 'bilinear'", name);
  return PGX_FILTER_NEAREST;
}
static double *pgx_num_array(VM *vm, Value *a, int i, int *out_n) {
  List *l = pgx_list(vm, a, i);
  if (!l) return NULL;
  double *arr = (double *)malloc((size_t)(l->len > 0 ? l->len : 1) * sizeof *arr);
  if (!arr) { pgx_fail(vm, "fault", "out of memory"); return NULL; }
  for (int k = 0; k < l->len; k++) {
    Value v = l->items[k];
    if (v.tag == VAL_NUM) arr[k] = v.n;
    else if (v.tag == VAL_INT) arr[k] = (double)v.i;
    else { free(arr); pgx_fail(vm, "type", "list element %d must be a Num", k + 1); return NULL; }
  }
  *out_n = l->len;
  return arr;
}
static pgx_color *pgx_color_array(VM *vm, Value *a, int i, int *out_n) {
  List *l = pgx_list(vm, a, i);
  if (!l) return NULL;
  pgx_color *arr = (pgx_color *)malloc((size_t)(l->len > 0 ? l->len : 1) * sizeof *arr);
  if (!arr) { pgx_fail(vm, "fault", "out of memory"); return NULL; }
  for (int k = 0; k < l->len; k++) {
    Value v = l->items[k];
    if (v.tag == VAL_INT && v.i >= 0 && v.i <= 0xFFFFFFFFLL) arr[k] = (pgx_color)v.i;
    else if (v.tag == VAL_NUM && v.n >= 0.0 && v.n <= 4294967295.0) arr[k] = (pgx_color)(uint32_t)v.n;
    else { free(arr); pgx_fail(vm, "type", "list element %d must be a colour Int", k + 1); return NULL; }
  }
  *out_n = l->len;
  return arr;
}
static int *pgx_int_array(VM *vm, Value *a, int i, int *out_n) {
  List *l = pgx_list(vm, a, i);
  if (!l) return NULL;
  int *arr = (int *)malloc((size_t)(l->len > 0 ? l->len : 1) * sizeof *arr);
  if (!arr) { pgx_fail(vm, "fault", "out of memory"); return NULL; }
  for (int k = 0; k < l->len; k++) {
    Value v = l->items[k];
    if (v.tag == VAL_INT && v.i >= INT32_MIN && v.i <= INT32_MAX) arr[k] = (int)v.i;
    else { free(arr); pgx_fail(vm, "type", "list element %d must be an Int", k + 1); return NULL; }
  }
  *out_n = l->len;
  return arr;
}
static Value pgx_int_value(VM *vm, pgx_color c) { (void)vm; return val_int((int64_t)c); }
static Value pgx_list_of_ints(VM *vm, const int64_t *vals, int n) {
  List *l = list_new(vm, n);
  vm_push(vm, val_obj(l));
  for (int i = 0; i < n; i++) list_push_value(vm, l, val_int(vals[i]));
  vm_pop(vm);
  return val_obj(l);
}
static Value pgx_map_of_ints(VM *vm, const char *const *keys, const int64_t *vals, int n) {
  Map *m = map_new(vm, n * 2 + 1);
  vm_push(vm, val_obj(m));
  for (int i = 0; i < n; i++) {
    Value k = val_obj(str_new(vm, keys[i], (int)strlen(keys[i])));
    map_set(vm, m, k, val_int(vals[i]));
  }
  vm_pop(vm);
  return val_obj(m);
}

/* ---- generation-checked handle pools --------------------------------- */
#define PGX_SLOT_BITS 24
#define PGX_SLOT_MASK ((1 << PGX_SLOT_BITS) - 1)
typedef struct PgxPool {
  const char *what;
  size_t item_size;
  void (*destroy)(void *item);
  struct { void *item; uint32_t gen; } *slots;
  int cap, live;
} PgxPool;

static int64_t pool_id_at(PgxPool *p, int s) {
  return ((int64_t)p->slots[s].gen << PGX_SLOT_BITS) | (int64_t)(s + 1);
}
static void *pool_add(PgxPool *p, int64_t *id) {
  int s = 0;
  if (p->live == p->cap) {
    s = p->cap;
    int cap = p->cap ? p->cap * 2 : 16;
    p->slots = (void *)realloc(p->slots, (size_t)cap * sizeof *p->slots);
    memset(p->slots + p->cap, 0, (size_t)(cap - p->cap) * sizeof *p->slots);
    p->cap = cap;
  } else {
    while (p->slots[s].item) s++;
  }
  p->slots[s].item = calloc(1, p->item_size);
  p->slots[s].gen = (p->slots[s].gen + 1) & 0x7fffffff;
  p->live++;
  *id = pool_id_at(p, s);
  return p->slots[s].item;
}
static void *pool_try(PgxPool *p, int64_t id) {
  int64_t s = (id & PGX_SLOT_MASK) - 1;
  if (id <= 0 || s < 0 || s >= p->cap || !p->slots[s].item) return NULL;
  return (int64_t)p->slots[s].gen == id >> PGX_SLOT_BITS ? p->slots[s].item : NULL;
}
static void *pool_get(VM *vm, PgxPool *p, int64_t id) {
  void *item = pool_try(p, id);
  if (!item && !vm->has_error)
    pgx_fail(vm, "handle", "this %s was already disposed", p->what);
  return item;
}
static void pool_remove(PgxPool *p, int64_t id) {
  void *item = pool_try(p, id);
  if (!item) return;
  p->slots[(id & PGX_SLOT_MASK) - 1].item = NULL;
  p->live--;
  if (p->destroy) p->destroy(item);
  free(item);
}
static void pool_clear(PgxPool *p) {
  for (int s = 0; s < p->cap; s++)
    if (p->slots[s].item) pool_remove(p, pool_id_at(p, s));
}

typedef struct { PgxImage img; } PgxImageHandle;
typedef struct { PgxCanvas canvas; } PgxCanvasHandle;
typedef struct {
  PgxImage *img; /* owned copy */
  int filter, repeat;
} PgxTextureHandle;
/* The handles embed their core structs by value, so only the owned
 * buffers are freed here — pgx_image_free / pgx_canvas_free would
 * also free the embedded struct itself. */
static void destroy_image(void *item) {
  PgxImage *img = &((PgxImageHandle *)item)->img;
  free(img->px);
  img->px = NULL;
}
static void destroy_canvas(void *item) {
  PgxCanvas *cv = &((PgxCanvasHandle *)item)->canvas;
  if (cv->img) { free(cv->img->px); free(cv->img); cv->img = NULL; }
  free(cv->depth);
}
static void destroy_texture(void *item) {
  pgx_image_free(((PgxTextureHandle *)item)->img);
}
static PgxPool image_pool = {"image", sizeof(PgxImageHandle), destroy_image};
static PgxPool canvas_pool = {"canvas", sizeof(PgxCanvasHandle), destroy_canvas};
static PgxPool texture_pool = {"texture", sizeof(PgxTextureHandle), destroy_texture};
static void destroy_shader(void *item) { pgx_shader_free(*(PgxShader **)item); }
static PgxPool shader_pool = {"shader", sizeof(PgxShader *), destroy_shader};
static long long draw_counter = 0;
#define PGX_DRAW() do { draw_counter++; } while (0)

/* Helpers: resolve handle -> core pointer, raising on stale ids. */
static PgxImage *get_image(VM *vm, Value *a, int i) {
  int64_t id = pgx_int(vm, a, i);
  if (vm->has_error) return NULL;
  PgxImageHandle *h = (PgxImageHandle *)pool_get(vm, &image_pool, id);
  return h ? &h->img : NULL;
}
static PgxCanvas *get_canvas(VM *vm, Value *a, int i) {
  int64_t id = pgx_int(vm, a, i);
  if (vm->has_error) return NULL;
  PgxCanvasHandle *h = (PgxCanvasHandle *)pool_get(vm, &canvas_pool, id);
  return h ? &h->canvas : NULL;
}
static PgxTextureHandle *get_texture(VM *vm, Value *a, int i) {
  int64_t id = pgx_int(vm, a, i);
  if (vm->has_error) return NULL;
  return (PgxTextureHandle *)pool_get(vm, &texture_pool, id);
}
static PgxShader *get_shader(VM *vm, Value *a, int i) {
  int64_t id = pgx_int(vm, a, i);
  if (vm->has_error) return NULL;
  PgxShader **slot = (PgxShader **)pool_get(vm, &shader_pool, id);
  return slot ? *slot : NULL;
}

/* ---- core / lifecycle -------------------------------------------------- */
PGX_FN(n_pgx_version) { (void)a; (void)argc; return val_obj(str_new(vm, PGX_VERSION, (int)strlen(PGX_VERSION))); }
PGX_FN(n_pgx_backends) {
  (void)argc;
  List *l = list_new(vm, pgx_backend_count());
  vm_push(vm, val_obj(l));
  for (int i = 0; i < pgx_backend_count(); i++)
    list_push_value(vm, l, val_obj(str_new(vm, pgx_backend_name(i), (int)strlen(pgx_backend_name(i)))));
  vm_pop(vm);
  return val_obj(l);
}
PGX_FN(n_pgx_backend_available) {
  return val_bool(pgx_backend_is_available(pgx_text(vm, a, 0)));
}
PGX_FN(n_pgx_backend_capabilities) {
  const char *name = pgx_text(vm, a, 0);
  PGX_CHECK();
  uint32_t caps = 0;
  if (!pgx_backend_capabilities(name, &caps)) {
    pgx_fail(vm, "value", "backend '%s' is not available (planned backends are not advertised as working)", name);
    return val_nil();
  }
  const char *keys[] = {"2d", "3d", "shaders", "offscreen", "image_io", "depth"};
  int64_t vals[6];
  for (int i = 0; i < 6; i++) vals[i] = (caps & (1u << i)) ? 1 : 0;
  return pgx_map_of_ints(vm, keys, vals, 6);
}
PGX_FN(n_pgx_stats) {
  PgxStats st = pgx_stats_get();
  const char *keys[] = {"draws", "pixels", "blits", "shader_pixels", "triangles", "images", "canvases", "shaders"};
  int64_t vals[8] = {draw_counter, st.pixels, st.blits, st.shader_pixels, st.triangles,
                     image_pool.live, canvas_pool.live, shader_pool.live};
  return pgx_map_of_ints(vm, keys, vals, 8);
}
PGX_FN(n_pgx_reset_stats) { pgx_stats_reset(); draw_counter = 0; return val_nil(); }
PGX_FN(n_pgx_dispose_all) {
  pool_clear(&image_pool);
  pool_clear(&canvas_pool);
  pool_clear(&texture_pool);
  pool_clear(&shader_pool);
  return val_nil();
}

/* ---- images -------------------------------------------------------------- */
PGX_FN(n_pgx_image_make) {
  int w = (int)pgx_int(vm, a, 0);
  int h = (int)pgx_int(vm, a, 1);
  int64_t fill = pgx_int(vm, a, 2);
  PGX_CHECK();
  if (w < 1 || h < 1 || w > PGX_MAX_DIM || h > PGX_MAX_DIM || (size_t)w * (size_t)h > (size_t)1 << 26) {
    pgx_fail(vm, "value", "image dimensions %dx%d are outside 1..%d", w, h, PGX_MAX_DIM);
    return val_nil();
  }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img.w = w; handle->img.h = h;
  handle->img.px = (pgx_color *)malloc((size_t)w * (size_t)h * sizeof *handle->img.px);
  if (!handle->img.px) { pool_remove(&image_pool, id); pgx_fail(vm, "fault", "out of memory"); return val_nil(); }
  for (long i = 0; i < (long)w * h; i++) handle->img.px[i] = (pgx_color)fill;
  return val_int(id);
}
PGX_FN(n_pgx_image_from_pixels) {
  int w = (int)pgx_int(vm, a, 0);
  int h = (int)pgx_int(vm, a, 1);
  int n;
  pgx_color *px = pgx_color_array(vm, a, 2, &n);
  PGX_CHECK();
  if (!px) return val_nil();
  if (n != w * h) {
    free(px);
    pgx_fail(vm, "value", "pixel list has %d entries for a %dx%d image", n, w, h);
    return val_nil();
  }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img.w = w; handle->img.h = h;
  handle->img.px = (pgx_color *)malloc((size_t)w * (size_t)h * sizeof *handle->img.px);
  if (!handle->img.px) { free(px); pool_remove(&image_pool, id); pgx_fail(vm, "fault", "out of memory"); return val_nil(); }
  memcpy(handle->img.px, px, (size_t)n * sizeof *px);
  free(px);
  return val_int(id);
}
PGX_FN(n_pgx_image_pixels) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int64_t *vals = (int64_t *)malloc((size_t)img->w * img->h * sizeof *vals);
  if (!vals) { pgx_fail(vm, "fault", "out of memory"); return val_nil(); }
  for (long i = 0; i < (long)img->w * img->h; i++) vals[i] = img->px[i];
  Value v = pgx_list_of_ints(vm, vals, img->w * img->h);
  free(vals);
  return v;
}
PGX_FN(n_pgx_image_pixel) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int x = (int)pgx_int(vm, a, 1);
  int y = (int)pgx_int(vm, a, 2);
  PGX_CHECK();
  if (x < 0 || y < 0 || x >= img->w || y >= img->h) {
    pgx_fail(vm, "value", "pixel (%d,%d) is outside %dx%d image", x, y, img->w, img->h);
    return val_nil();
  }
  return pgx_int_value(vm, img->px[(size_t)y * img->w + x]);
}
PGX_FN(n_pgx_image_set_pixel) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int x = (int)pgx_int(vm, a, 1);
  int y = (int)pgx_int(vm, a, 2);
  int64_t c = pgx_int(vm, a, 3);
  PGX_CHECK();
  if (!pgx_image_set_pixel(img, x, y, (pgx_color)c)) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_image_fill) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int64_t c = pgx_int(vm, a, 1);
  PGX_CHECK();
  pgx_image_fill(img, (pgx_color)c);
  return val_nil();
}
PGX_FN(n_pgx_image_invert) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  pgx_image_invert(img);
  return val_nil();
}
PGX_FN(n_pgx_image_grayscale) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  pgx_image_grayscale(img);
  return val_nil();
}
PGX_FN(n_pgx_image_threshold) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int level = (int)pgx_int(vm, a, 1);
  PGX_CHECK();
  if (!pgx_image_threshold(img, level)) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_image_flip_h) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  pgx_image_flip_h(img);
  return val_nil();
}
PGX_FN(n_pgx_image_flip_v) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  pgx_image_flip_v(img);
  return val_nil();
}
PGX_FN(n_pgx_image_blur) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int radius = (int)pgx_int(vm, a, 1);
  PGX_CHECK();
  if (!pgx_image_box_blur(img, radius)) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_image_blend) {
  PgxImage *dst = get_image(vm, a, 0);
  if (!dst) return val_nil();
  PgxImage *src = get_image(vm, a, 1);
  if (!src) return val_nil();
  double alpha = pgx_num(vm, a, 2);
  PGX_CHECK();
  pgx_image_blend(dst, src, alpha);
  return val_nil();
}
PGX_FN(n_pgx_image_crop) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int x = (int)pgx_int(vm, a, 1), y = (int)pgx_int(vm, a, 2);
  int w = (int)pgx_int(vm, a, 3), h = (int)pgx_int(vm, a, 4);
  PGX_CHECK();
  PgxImage *copy = pgx_image_crop(img, x, y, w, h);
  if (!copy) { pgx_fail(vm, "value", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img = *copy;
  free(copy);
  return val_int(id);
}
PGX_FN(n_pgx_image_resize) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int w = (int)pgx_int(vm, a, 1), h = (int)pgx_int(vm, a, 2);
  int filter = pgx_filter_by_name(vm, pgx_text(vm, a, 3));
  PGX_CHECK();
  PgxImage *copy = pgx_image_resize(img, w, h, filter);
  if (!copy) { pgx_fail(vm, "value", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img = *copy;
  free(copy);
  return val_int(id);
}
PGX_FN(n_pgx_image_load) {
  /* Returns List[Int] [handle, width, height] so callers get the size. */
  const char *path = pgx_text(vm, a, 0);
  PGX_CHECK();
  PgxImage *img = pgx_image_load(path);
  if (!img) { pgx_fail(vm, "io", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img = *img;
  int64_t vals[3] = {id, img->w, img->h};
  free(img);
  return pgx_list_of_ints(vm, vals, 3);
}
PGX_FN(n_pgx_image_save) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  const char *path = pgx_text(vm, a, 1);
  PGX_CHECK();
  if (!pgx_image_save(img, path)) pgx_fail(vm, "io", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_image_dispose) {
  int64_t id = pgx_int(vm, a, 0);
  PGX_CHECK();
  pool_remove(&image_pool, id);
  return val_nil();
}
PGX_FN(n_pgx_image_histogram) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  int hist[256];
  if (!pgx_image_histogram(img, hist)) { pgx_fail(vm, "value", "%s", pgx_last_error()); return val_nil(); }
  int64_t vals[256];
  for (int i = 0; i < 256; i++) vals[i] = hist[i];
  return pgx_list_of_ints(vm, vals, 256);
}

/* ---- textures (image-backed, software) ----------------------------------- */
PGX_FN(n_pgx_texture_from_image) {
  PgxImage *img = get_image(vm, a, 0);
  if (!img) return val_nil();
  PgxImage *copy = pgx_image_clone(img);
  if (!copy) { pgx_fail(vm, "fault", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxTextureHandle *t = (PgxTextureHandle *)pool_add(&texture_pool, &id);
  t->img = copy;
  t->filter = PGX_FILTER_NEAREST;
  t->repeat = 0;
  return val_int(id);
}
PGX_FN(n_pgx_texture_load) {
  /* Returns List[Int] [handle, width, height]. */
  const char *path = pgx_text(vm, a, 0);
  PGX_CHECK();
  PgxImage *img = pgx_image_load(path);
  if (!img) { pgx_fail(vm, "io", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxTextureHandle *t = (PgxTextureHandle *)pool_add(&texture_pool, &id);
  t->img = img;
  t->filter = PGX_FILTER_NEAREST;
  t->repeat = 0;
  int64_t vals[3] = {id, img->w, img->h};
  return pgx_list_of_ints(vm, vals, 3);
}
PGX_FN(n_pgx_texture_set_filter) {
  PgxTextureHandle *t = get_texture(vm, a, 0);
  if (!t) return val_nil();
  t->filter = pgx_filter_by_name(vm, pgx_text(vm, a, 1));
  return val_nil();
}
PGX_FN(n_pgx_texture_set_repeat) {
  PgxTextureHandle *t = get_texture(vm, a, 0);
  if (!t) return val_nil();
  t->repeat = pgx_bool(vm, a, 1) ? 1 : 0;
  return val_nil();
}
PGX_FN(n_pgx_texture_dispose) {
  int64_t id = pgx_int(vm, a, 0);
  PGX_CHECK();
  pool_remove(&texture_pool, id);
  return val_nil();
}

/* ---- canvases -------------------------------------------------------------- */
PGX_FN(n_pgx_canvas_make) {
  int w = (int)pgx_int(vm, a, 0);
  int h = (int)pgx_int(vm, a, 1);
  bool depth = pgx_bool(vm, a, 2);
  PGX_CHECK();
  PgxCanvas *cv = pgx_canvas_new(w, h, depth ? 1 : 0);
  if (!cv) { pgx_fail(vm, "value", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxCanvasHandle *handle = (PgxCanvasHandle *)pool_add(&canvas_pool, &id);
  handle->canvas = *cv;
  free(cv);
  return val_int(id);
}
PGX_FN(n_pgx_canvas_dispose) {
  int64_t id = pgx_int(vm, a, 0);
  PGX_CHECK();
  pool_remove(&canvas_pool, id);
  return val_nil();
}
PGX_FN(n_pgx_canvas_to_image) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  PgxImage *copy = pgx_canvas_to_image(cv);
  if (!copy) { pgx_fail(vm, "fault", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxImageHandle *handle = (PgxImageHandle *)pool_add(&image_pool, &id);
  handle->img = *copy;
  free(copy);
  return val_int(id);
}
PGX_FN(n_pgx_canvas_save_image) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  const char *path = pgx_text(vm, a, 1);
  PGX_CHECK();
  if (!pgx_image_save(cv->img, path)) pgx_fail(vm, "io", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_save) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  if (!pgx_canvas_save(cv)) pgx_fail(vm, "fault", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_restore) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  if (!pgx_canvas_restore(cv)) pgx_fail(vm, "fault", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_set_transform) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double v[6];
  for (int i = 0; i < 6; i++) v[i] = pgx_num(vm, a, 1 + i);
  PGX_CHECK();
  pgx_canvas_set_transform(cv, (float)v[0], (float)v[1], (float)v[2], (float)v[3], (float)v[4], (float)v[5]);
  return val_nil();
}
PGX_FN(n_pgx_canvas_identity) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  pgx_canvas_identity(cv);
  return val_nil();
}
PGX_FN(n_pgx_canvas_translate) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2);
  PGX_CHECK();
  pgx_canvas_translate(cv, (float)x, (float)y);
  return val_nil();
}
PGX_FN(n_pgx_canvas_scale) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2);
  PGX_CHECK();
  pgx_canvas_scale(cv, (float)x, (float)y);
  return val_nil();
}
PGX_FN(n_pgx_canvas_rotate) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double d = pgx_num(vm, a, 1);
  PGX_CHECK();
  pgx_canvas_rotate(cv, (float)d);
  return val_nil();
}
PGX_FN(n_pgx_canvas_set_fill) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  pgx_canvas_set_fill(cv, (pgx_color)pgx_int(vm, a, 1));
  return val_nil();
}
PGX_FN(n_pgx_canvas_set_stroke) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  pgx_canvas_set_stroke(cv, (pgx_color)pgx_int(vm, a, 1));
  return val_nil();
}
PGX_FN(n_pgx_canvas_set_line_width) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  pgx_canvas_set_line_width(cv, (float)pgx_num(vm, a, 1));
  return val_nil();
}
PGX_FN(n_pgx_canvas_set_blend) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  int mode;
  if (!pgx_blend_mode_by_name(pgx_text(vm, a, 1), &mode)) {
    pgx_fail(vm, "value", "blend mode '%s' is not one of over, replace, add, multiply, screen", pgx_text(vm, a, 1));
    return val_nil();
  }
  pgx_canvas_set_blend(cv, mode);
  return val_nil();
}
PGX_FN(n_pgx_canvas_clip) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2), w = pgx_num(vm, a, 3), h = pgx_num(vm, a, 4);
  PGX_CHECK();
  if (!pgx_canvas_clip(cv, (float)x, (float)y, (float)w, (float)h)) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_reset_clip) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  pgx_canvas_reset_clip(cv);
  return val_nil();
}
PGX_FN(n_pgx_canvas_clear) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  PGX_DRAW();
  pgx_canvas_clear(cv, (pgx_color)pgx_int(vm, a, 1));
  return val_nil();
}
PGX_FN(n_pgx_canvas_point) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2);
  int64_t c = pgx_int(vm, a, 3);
  PGX_CHECK();
  PGX_DRAW();
  pgx_canvas_point(cv, (float)x, (float)y, (pgx_color)c);
  return val_nil();
}
PGX_FN(n_pgx_canvas_line) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x1 = pgx_num(vm, a, 1), y1 = pgx_num(vm, a, 2), x2 = pgx_num(vm, a, 3), y2 = pgx_num(vm, a, 4);
  int64_t c = pgx_int(vm, a, 5);
  double w = pgx_num(vm, a, 6);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_line(cv, (float)x1, (float)y1, (float)x2, (float)y2, (pgx_color)c, (float)w))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
static bool canvas_rect_n(VM *vm, Value *a, int what) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return false;
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2), w = pgx_num(vm, a, 3), h = pgx_num(vm, a, 4);
  PGX_DRAW();
  bool ok;
  if (what == 0) {
    int64_t c = pgx_int(vm, a, 5);
    if (vm->has_error) return false;
    ok = pgx_canvas_rect(cv, (float)x, (float)y, (float)w, (float)h, (pgx_color)c);
  } else if (what == 1) {
    int64_t c = pgx_int(vm, a, 5);
    double width = pgx_num(vm, a, 6);
    if (vm->has_error) return false;
    ok = pgx_canvas_rect_outline(cv, (float)x, (float)y, (float)w, (float)h, (pgx_color)c, (float)width);
  } else if (what == 2) {
    double r = pgx_num(vm, a, 5);
    int64_t c = pgx_int(vm, a, 6);
    if (vm->has_error) return false;
    ok = pgx_canvas_rect_round(cv, (float)x, (float)y, (float)w, (float)h, (float)r, (pgx_color)c);
  } else {
    double r = pgx_num(vm, a, 5);
    int64_t c = pgx_int(vm, a, 6);
    double width = pgx_num(vm, a, 7);
    if (vm->has_error) return false;
    ok = pgx_canvas_rect_round_outline(cv, (float)x, (float)y, (float)w, (float)h, (float)r, (pgx_color)c, (float)width);
  }
  if (!ok) pgx_fail(vm, "value", "%s", pgx_last_error());
  return true;
}
PGX_FN(n_pgx_canvas_rect) { canvas_rect_n(vm, a, 0); return val_nil(); }
PGX_FN(n_pgx_canvas_rect_outline) { canvas_rect_n(vm, a, 1); return val_nil(); }
PGX_FN(n_pgx_canvas_rect_round) { canvas_rect_n(vm, a, 2); return val_nil(); }
PGX_FN(n_pgx_canvas_rect_round_outline) { canvas_rect_n(vm, a, 3); return val_nil(); }
PGX_FN(n_pgx_canvas_ellipse) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double cx = pgx_num(vm, a, 1), cy = pgx_num(vm, a, 2), rx = pgx_num(vm, a, 3), ry = pgx_num(vm, a, 4);
  int64_t c = pgx_int(vm, a, 5);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_ellipse(cv, (float)cx, (float)cy, (float)rx, (float)ry, (pgx_color)c))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_ellipse_outline) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double cx = pgx_num(vm, a, 1), cy = pgx_num(vm, a, 2), rx = pgx_num(vm, a, 3), ry = pgx_num(vm, a, 4);
  int64_t c = pgx_int(vm, a, 5);
  double w = pgx_num(vm, a, 6);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_ellipse_outline(cv, (float)cx, (float)cy, (float)rx, (float)ry, (pgx_color)c, (float)w))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_circle) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double cx = pgx_num(vm, a, 1), cy = pgx_num(vm, a, 2), r = pgx_num(vm, a, 3);
  int64_t c = pgx_int(vm, a, 4);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_circle(cv, (float)cx, (float)cy, (float)r, (pgx_color)c))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_circle_outline) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double cx = pgx_num(vm, a, 1), cy = pgx_num(vm, a, 2), r = pgx_num(vm, a, 3);
  int64_t c = pgx_int(vm, a, 4);
  double w = pgx_num(vm, a, 5);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_circle_outline(cv, (float)cx, (float)cy, (float)r, (pgx_color)c, (float)w))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_triangle) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double v[6];
  for (int i = 0; i < 6; i++) v[i] = pgx_num(vm, a, 1 + i);
  int64_t c = pgx_int(vm, a, 7);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_triangle(cv, (float)v[0], (float)v[1], (float)v[2], (float)v[3], (float)v[4], (float)v[5], (pgx_color)c))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_polygon) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  int n;
  double *pts = pgx_num_array(vm, a, 1, &n);
  if (!pts) return val_nil();
  int64_t c = pgx_int(vm, a, 2);
  PGX_CHECK();
  if (n % 2 != 0 || n < 6) { free(pts); pgx_fail(vm, "value", "polygon needs an even number of coordinates, at least 6"); return val_nil(); }
  PGX_DRAW();
  float *fpts = (float *)malloc((size_t)n * sizeof *fpts);
  for (int i = 0; i < n; i++) fpts[i] = (float)pts[i];
  bool ok = pgx_canvas_polygon(cv, fpts, n / 2, (pgx_color)c);
  free(fpts); free(pts);
  if (!ok) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_polyline) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  int n;
  double *pts = pgx_num_array(vm, a, 1, &n);
  if (!pts) return val_nil();
  int64_t c = pgx_int(vm, a, 2);
  double w = pgx_num(vm, a, 3);
  bool close = pgx_bool(vm, a, 4);
  PGX_CHECK();
  if (n % 2 != 0 || n < 4) { free(pts); pgx_fail(vm, "value", "polyline needs an even number of coordinates, at least 4"); return val_nil(); }
  PGX_DRAW();
  float *fpts = (float *)malloc((size_t)n * sizeof *fpts);
  for (int i = 0; i < n; i++) fpts[i] = (float)pts[i];
  bool ok = pgx_canvas_polyline(cv, fpts, n / 2, (pgx_color)c, (float)w, close ? 1 : 0);
  free(fpts); free(pts);
  if (!ok) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_gradient_rect) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  double x = pgx_num(vm, a, 1), y = pgx_num(vm, a, 2), w = pgx_num(vm, a, 3), h = pgx_num(vm, a, 4);
  double gx1 = pgx_num(vm, a, 5), gy1 = pgx_num(vm, a, 6), gx2 = pgx_num(vm, a, 7), gy2 = pgx_num(vm, a, 8);
  int ns, nc;
  double *stops = pgx_num_array(vm, a, 9, &ns);
  pgx_color *colors = pgx_color_array(vm, a, 10, &nc);
  PGX_CHECK();
  if (!stops || !colors) { free(stops); free(colors); return val_nil(); }
  if (ns != nc || ns < 2) {
    free(stops); free(colors);
    pgx_fail(vm, "value", "gradient needs equal stop/colour counts, at least 2");
    return val_nil();
  }
  PGX_DRAW();
  bool ok = pgx_canvas_gradient_rect(cv, (float)x, (float)y, (float)w, (float)h,
                                      (float)gx1, (float)gy1, (float)gx2, (float)gy2,
                                      stops, colors, ns);
  free(stops); free(colors);
  if (!ok) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_draw_image) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  PgxImage *src = get_image(vm, a, 1);
  if (!src) return val_nil();
  double dx = pgx_num(vm, a, 2), dy = pgx_num(vm, a, 3), dw = pgx_num(vm, a, 4), dh = pgx_num(vm, a, 5);
  double sx = pgx_num(vm, a, 6), sy = pgx_num(vm, a, 7), sw = pgx_num(vm, a, 8), sh = pgx_num(vm, a, 9);
  int filter = pgx_filter_by_name(vm, pgx_text(vm, a, 10));
  bool repeat = pgx_bool(vm, a, 11);
  int64_t tint = pgx_int(vm, a, 12);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_draw_image(cv, src, (float)dx, (float)dy, (float)dw, (float)dh,
                             (float)sx, (float)sy, (float)sw, (float)sh,
                             filter, repeat ? 1 : 0, (pgx_color)tint))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_draw_texture) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  PgxTextureHandle *t = get_texture(vm, a, 1);
  if (!t) return val_nil();
  double dx = pgx_num(vm, a, 2), dy = pgx_num(vm, a, 3), dw = pgx_num(vm, a, 4), dh = pgx_num(vm, a, 5);
  double sx = pgx_num(vm, a, 6), sy = pgx_num(vm, a, 7), sw = pgx_num(vm, a, 8), sh = pgx_num(vm, a, 9);
  int64_t tint = pgx_int(vm, a, 10);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_draw_image(cv, t->img, (float)dx, (float)dy, (float)dw, (float)dh,
                             (float)sx, (float)sy, (float)sw, (float)sh,
                             t->filter, t->repeat, (pgx_color)tint))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_canvas_pixel) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  int x = (int)pgx_int(vm, a, 1), y = (int)pgx_int(vm, a, 2);
  PGX_CHECK();
  if (x < 0 || y < 0 || x >= cv->img->w || y >= cv->img->h) {
    pgx_fail(vm, "value", "pixel (%d,%d) is outside %dx%d canvas", x, y, cv->img->w, cv->img->h);
    return val_nil();
  }
  return pgx_int_value(vm, cv->img->px[(size_t)y * cv->img->w + x]);
}
PGX_FN(n_pgx_font_has) { return val_bool(pgx_font_has((unsigned int)pgx_int(vm, a, 0))); }
PGX_FN(n_pgx_font_text_width) {
  const char *text = pgx_text(vm, a, 0);
  double size = pgx_num(vm, a, 1);
  PGX_CHECK();
  return val_num(pgx_font_text_width(text, size));
}
PGX_FN(n_pgx_canvas_text) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  const char *text = pgx_text(vm, a, 1);
  double x = pgx_num(vm, a, 2), y = pgx_num(vm, a, 3), size = pgx_num(vm, a, 4);
  int64_t c = pgx_int(vm, a, 5);
  int align = (int)pgx_int(vm, a, 6);
  double line_width = pgx_num(vm, a, 7);
  PGX_CHECK();
  PGX_DRAW();
  if (!pgx_canvas_text(cv, text, (float)x, (float)y, size, (pgx_color)c, align, (float)line_width))
    pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}

/* ---- shaders -------------------------------------------------------------- */
PGX_FN(n_pgx_shader_compile) {
  const char *source = pgx_text(vm, a, 0);
  PGX_CHECK();
  PgxShader *sh = pgx_shader_compile(source);
  if (!sh) { pgx_fail(vm, "shader", "%s", pgx_last_error()); return val_nil(); }
  int64_t id;
  PgxShader **slot = (PgxShader **)pool_add(&shader_pool, &id);
  *slot = sh;
  return val_int(id);
}
PGX_FN(n_pgx_shader_is_builtin) { return val_bool(pgx_shader_is_builtin(pgx_text(vm, a, 0))); }
PGX_FN(n_pgx_shader_dispose) {
  int64_t id = pgx_int(vm, a, 0);
  PGX_CHECK();
  pool_remove(&shader_pool, id);
  return val_nil();
}
PGX_FN(n_pgx_shader_set_uniform) {
  PgxShader *sh = get_shader(vm, a, 0);
  if (!sh) return val_nil();
  const char *name = pgx_text(vm, a, 1);
  double value = pgx_num(vm, a, 2);
  PGX_CHECK();
  if (!pgx_shader_set_uniform(sh, name, value)) pgx_fail(vm, "value", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_shader_apply_image) {
  PgxShader *sh = get_shader(vm, a, 0);
  if (!sh) return val_nil();
  PgxImage *img = get_image(vm, a, 1);
  if (!img) return val_nil();
  double time = pgx_num(vm, a, 2);
  PGX_CHECK();
  if (!pgx_shader_apply(img, img, sh, time)) pgx_fail(vm, "shader", "%s", pgx_last_error());
  return val_nil();
}
PGX_FN(n_pgx_shader_apply_canvas) {
  PgxShader *sh = get_shader(vm, a, 0);
  if (!sh) return val_nil();
  PgxCanvas *cv = get_canvas(vm, a, 1);
  if (!cv) return val_nil();
  double time = pgx_num(vm, a, 2);
  PGX_CHECK();
  if (!pgx_shader_apply(cv->img, cv->img, sh, time)) pgx_fail(vm, "shader", "%s", pgx_last_error());
  return val_nil();
}

/* ---- 3D ------------------------------------------------------------------ */
PGX_FN(n_pgx_render_mesh) {
  PgxCanvas *cv = get_canvas(vm, a, 0);
  if (!cv) return val_nil();
  int np = 0, nn = 0, ni = 0, nv = 0, nproj = 0, nlights_params = 0;
  double *positions = pgx_num_array(vm, a, 1, &np);
  double *normals = pgx_num_array(vm, a, 2, &nn);
  int *indices = pgx_int_array(vm, a, 3, &ni);
  double *view = pgx_num_array(vm, a, 4, &nv);
  double *proj = pgx_num_array(vm, a, 5, &nproj);
  int64_t material = pgx_int(vm, a, 6);
  double diffuse = pgx_num(vm, a, 7), ambient = pgx_num(vm, a, 8);
  bool wireframe = pgx_bool(vm, a, 9);
  bool cull = pgx_bool(vm, a, 10);
  double *light_params = pgx_num_array(vm, a, 11, &nlights_params);
  int nlight_colors;
  pgx_color *light_colors = pgx_color_array(vm, a, 12, &nlight_colors);
  PGX_CHECK();
  if (!positions || !view || !proj || !light_params || !light_colors) {
    free(positions); free(normals); free(indices); free(view); free(proj);
    free(light_params); free(light_colors);
    return val_nil();
  }
  if (np % 3 != 0 || nn % 3 != 0) {
    pgx_fail(vm, "value", "positions and normals must have a multiple of 3 components");
  } else if (nv != 16 || nproj != 16) {
    pgx_fail(vm, "value", "view and projection matrices must have 16 elements");
  } else if (nn != 0 && nn != np) {
    pgx_fail(vm, "value", "normals must be empty or have the same count as positions");
  } else if (nlights_params % 5 != 0 || nlight_colors != nlights_params / 5) {
    pgx_fail(vm, "value", "lights need 5 parameters (kind, v0, v1, v2, intensity) and one colour each");
  } else {
    int nlights = nlights_params / 5;
    PgxLight *lights = (PgxLight *)malloc((size_t)(nlights > 0 ? nlights : 1) * sizeof *lights);
    for (int i = 0; i < nlights; i++) {
      lights[i].kind = (int)light_params[i * 5];
      lights[i].v[0] = light_params[i * 5 + 1];
      lights[i].v[1] = light_params[i * 5 + 2];
      lights[i].v[2] = light_params[i * 5 + 3];
      lights[i].color = light_colors[i];
      lights[i].intensity = light_params[i * 5 + 4];
    }
    PGX_DRAW();
    bool ok = pgx_render_mesh(cv, positions, np / 3, nn ? normals : NULL,
                              ni ? indices : NULL, ni, view, proj,
                              (pgx_color)material, diffuse, ambient,
                              wireframe ? 1 : 0, cull ? 1 : 0, lights, nlights);
    free(lights);
    if (!ok) pgx_fail(vm, "value", "%s", pgx_last_error());
  }
  free(positions); free(normals); free(indices); free(view); free(proj);
  free(light_params); free(light_colors);
  return val_nil();
}

/* ---- registry -------------------------------------------------------------- */
static const NativeEntry pgx_natives[] = {
  {"pgx_version", n_pgx_version, 0},
  {"pgx_backends", n_pgx_backends, 0},
  {"pgx_backend_available", n_pgx_backend_available, 1},
  {"pgx_backend_capabilities", n_pgx_backend_capabilities, 1},
  {"pgx_stats", n_pgx_stats, 0},
  {"pgx_reset_stats", n_pgx_reset_stats, 0},
  {"pgx_dispose_all", n_pgx_dispose_all, 0},
  {"pgx_image_make", n_pgx_image_make, 3},
  {"pgx_image_from_pixels", n_pgx_image_from_pixels, 3},
  {"pgx_image_pixels", n_pgx_image_pixels, 1},
  {"pgx_image_pixel", n_pgx_image_pixel, 3},
  {"pgx_image_set_pixel", n_pgx_image_set_pixel, 4},
  {"pgx_image_fill", n_pgx_image_fill, 2},
  {"pgx_image_invert", n_pgx_image_invert, 1},
  {"pgx_image_grayscale", n_pgx_image_grayscale, 1},
  {"pgx_image_threshold", n_pgx_image_threshold, 2},
  {"pgx_image_flip_h", n_pgx_image_flip_h, 1},
  {"pgx_image_flip_v", n_pgx_image_flip_v, 1},
  {"pgx_image_blur", n_pgx_image_blur, 2},
  {"pgx_image_blend", n_pgx_image_blend, 3},
  {"pgx_image_crop", n_pgx_image_crop, 5},
  {"pgx_image_resize", n_pgx_image_resize, 4},
  {"pgx_image_load", n_pgx_image_load, 1},
  {"pgx_image_save", n_pgx_image_save, 2},
  {"pgx_image_dispose", n_pgx_image_dispose, 1},
  {"pgx_image_histogram", n_pgx_image_histogram, 1},
  {"pgx_texture_from_image", n_pgx_texture_from_image, 1},
  {"pgx_texture_load", n_pgx_texture_load, 1},
  {"pgx_texture_set_filter", n_pgx_texture_set_filter, 2},
  {"pgx_texture_set_repeat", n_pgx_texture_set_repeat, 2},
  {"pgx_texture_dispose", n_pgx_texture_dispose, 1},
  {"pgx_canvas_make", n_pgx_canvas_make, 3},
  {"pgx_canvas_dispose", n_pgx_canvas_dispose, 1},
  {"pgx_canvas_to_image", n_pgx_canvas_to_image, 1},
  {"pgx_canvas_save_image", n_pgx_canvas_save_image, 2},
  {"pgx_canvas_save", n_pgx_canvas_save, 1},
  {"pgx_canvas_restore", n_pgx_canvas_restore, 1},
  {"pgx_canvas_set_transform", n_pgx_canvas_set_transform, 7},
  {"pgx_canvas_identity", n_pgx_canvas_identity, 1},
  {"pgx_canvas_translate", n_pgx_canvas_translate, 3},
  {"pgx_canvas_scale", n_pgx_canvas_scale, 3},
  {"pgx_canvas_rotate", n_pgx_canvas_rotate, 2},
  {"pgx_canvas_set_fill", n_pgx_canvas_set_fill, 2},
  {"pgx_canvas_set_stroke", n_pgx_canvas_set_stroke, 2},
  {"pgx_canvas_set_line_width", n_pgx_canvas_set_line_width, 2},
  {"pgx_canvas_set_blend", n_pgx_canvas_set_blend, 2},
  {"pgx_canvas_clip", n_pgx_canvas_clip, 5},
  {"pgx_canvas_reset_clip", n_pgx_canvas_reset_clip, 1},
  {"pgx_canvas_clear", n_pgx_canvas_clear, 2},
  {"pgx_canvas_point", n_pgx_canvas_point, 4},
  {"pgx_canvas_line", n_pgx_canvas_line, 7},
  {"pgx_canvas_rect", n_pgx_canvas_rect, 6},
  {"pgx_canvas_rect_outline", n_pgx_canvas_rect_outline, 7},
  {"pgx_canvas_rect_round", n_pgx_canvas_rect_round, 7},
  {"pgx_canvas_rect_round_outline", n_pgx_canvas_rect_round_outline, 8},
  {"pgx_canvas_ellipse", n_pgx_canvas_ellipse, 6},
  {"pgx_canvas_ellipse_outline", n_pgx_canvas_ellipse_outline, 7},
  {"pgx_canvas_circle", n_pgx_canvas_circle, 5},
  {"pgx_canvas_circle_outline", n_pgx_canvas_circle_outline, 6},
  {"pgx_canvas_triangle", n_pgx_canvas_triangle, 8},
  {"pgx_canvas_polygon", n_pgx_canvas_polygon, 3},
  {"pgx_canvas_polyline", n_pgx_canvas_polyline, 5},
  {"pgx_canvas_gradient_rect", n_pgx_canvas_gradient_rect, 11},
  {"pgx_canvas_draw_image", n_pgx_canvas_draw_image, 13},
  {"pgx_canvas_draw_texture", n_pgx_canvas_draw_texture, 11},
  {"pgx_canvas_pixel", n_pgx_canvas_pixel, 3},
  {"pgx_font_has", n_pgx_font_has, 1},
  {"pgx_font_text_width", n_pgx_font_text_width, 2},
  {"pgx_canvas_text", n_pgx_canvas_text, 8},
  {"pgx_shader_compile", n_pgx_shader_compile, 1},
  {"pgx_shader_is_builtin", n_pgx_shader_is_builtin, 1},
  {"pgx_shader_dispose", n_pgx_shader_dispose, 1},
  {"pgx_shader_set_uniform", n_pgx_shader_set_uniform, 3},
  {"pgx_shader_apply_image", n_pgx_shader_apply_image, 3},
  {"pgx_shader_apply_canvas", n_pgx_shader_apply_canvas, 3},
  {"pgx_render_mesh", n_pgx_render_mesh, 13},
  {NULL, NULL, 0}
};
const NativeEntry *pgx_native_find(const char *name) {
  for (int i = 0; pgx_natives[i].name; i++)
    if (strcmp(name, pgx_natives[i].name) == 0) return &pgx_natives[i];
  return NULL;
}
