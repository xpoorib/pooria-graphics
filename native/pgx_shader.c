#include "pgx.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

/* Software pixel shaders.
 *
 * A program is either a built-in effect name, or a single expression
 * producing a vec4. Variables: uv (vec2, 0..1), color (vec4 input
 * pixel), time (float), iResolution (vec2), u_<name> (float uniforms
 * set with pgx_shader_set_uniform). Functions: sin cos tan sqrt abs
 * min max clamp mix smoothstep length dot pow floor ceil fract mod
 * step sign, constructors vec2/vec3/vec4, swizzles .xyzw/.rgba.
 * No loops, no state: evaluation is pure and deterministic. */

enum { N_NUM, N_VAR, N_UNIFORM, N_UNARY, N_BINARY, N_CALL, N_SWIZZLE, N_CTOR };
typedef struct Expr Expr;
struct Expr {
  int kind;
  double num;
  int var;        /* 0 uv, 1 color, 2 time, 3 iResolution */
  char name[32];  /* uniform or function name */
  int op;         /* unary/binary operator char, or function id */
  int nchild;
  Expr *child[4];
  int swizzle[4]; /* component indices */
  int nswizzle;
};

enum { FN_SIN, FN_COS, FN_TAN, FN_SQRT, FN_ABS, FN_MIN, FN_MAX, FN_CLAMP, FN_MIX,
       FN_SMOOTHSTEP, FN_LENGTH, FN_DOT, FN_POW, FN_FLOOR, FN_CEIL, FN_FRACT,
       FN_MOD, FN_STEP, FN_SIGN, FN_COUNT };

static int fn_id(const char *name) {
  static const char *names[] = {"sin", "cos", "tan", "sqrt", "abs", "min", "max", "clamp",
                                "mix", "smoothstep", "length", "dot", "pow", "floor", "ceil",
                                "fract", "mod", "step", "sign", NULL};
  for (int i = 0; names[i]; i++)
    if (strcmp(name, names[i]) == 0) return i;
  return -1;
}
static int var_id(const char *name) {
  if (strcmp(name, "uv") == 0) return 0;
  if (strcmp(name, "color") == 0) return 1;
  if (strcmp(name, "time") == 0) return 2;
  if (strcmp(name, "iResolution") == 0) return 3;
  return -1;
}

typedef struct {
  const char *src;
  size_t pos;
  int error;
  char err[192];
} Parser;

static void perr(Parser *p, const char *fmt, ...) {
  if (p->error) return;
  p->error = 1;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(p->err, sizeof p->err, fmt, ap);
  va_end(ap);
}

static Expr *expr_new(int kind) {
  Expr *e = (Expr *)calloc(1, sizeof *e);
  if (e) e->kind = kind;
  return e;
}
static void expr_free(Expr *e) {
  if (!e) return;
  for (int i = 0; i < e->nchild; i++) expr_free(e->child[i]);
  free(e);
}
static void skip_ws(Parser *p) {
  while (p->src[p->pos] && isspace((unsigned char)p->src[p->pos])) p->pos++;
}
static int peek(Parser *p) { skip_ws(p); return (unsigned char)p->src[p->pos]; }
static bool take(Parser *p, char c) {
  skip_ws(p);
  if (p->src[p->pos] == c) { p->pos++; return true; }
  return false;
}
static bool read_ident(Parser *p, char *out, size_t cap) {
  skip_ws(p);
  size_t n = 0;
  while (p->src[p->pos] && (isalnum((unsigned char)p->src[p->pos]) || p->src[p->pos] == '_')) {
    if (n + 1 < cap) out[n++] = p->src[p->pos];
    p->pos++;
  }
  out[n] = 0;
  return n > 0;
}
static bool read_number(Parser *p, double *out) {
  skip_ws(p);
  const char *start = p->src + p->pos;
  char *end = NULL;
  double v = strtod(start, &end);
  if (end == start) return false;
  p->pos += (size_t)(end - start);
  *out = v;
  return true;
}
static Expr *parse_expr(Parser *p);

static Expr *parse_primary(Parser *p) {
  int c = peek(p);
  if (c == '(') {
    p->pos++;
    Expr *e = parse_expr(p);
    if (!take(p, ')')) { perr(p, "expected ')' in shader expression"); expr_free(e); return NULL; }
    return e;
  }
  double num;
  if (read_number(p, &num)) {
    Expr *e = expr_new(N_NUM);
    if (e) e->num = num;
    return e;
  }
  char name[32];
  if (!read_ident(p, name, sizeof name)) {
    perr(p, "expected a value in shader expression at offset %zu", p->pos);
    return NULL;
  }
  if (strcmp(name, "vec2") == 0 || strcmp(name, "vec3") == 0 || strcmp(name, "vec4") == 0) {
    int want = name[3] - '0';
    if (!take(p, '(')) { perr(p, "expected '(' after %s", name); return NULL; }
    Expr *e = expr_new(N_CTOR);
    if (!e) return NULL;
    while (1) {
      Expr *a = parse_expr(p);
      if (!a) { expr_free(e); return NULL; }
      if (e->nchild < 4) e->child[e->nchild] = a;
      e->nchild++;
      if (!take(p, ',')) break;
    }
    if (!take(p, ')')) { perr(p, "expected ')' after %s arguments", name); expr_free(e); return NULL; }
    if (e->nchild < 1 || e->nchild > want) {
      perr(p, "%s takes 1..%d arguments (components must total %d, or one scalar broadcasts)", name, want, want);
      expr_free(e); return NULL;
    }
    e->op = want; /* target component count */
    return e;
  }
  int fid = fn_id(name);
  if (fid >= 0) {
    if (!take(p, '(')) { perr(p, "expected '(' after %s", name); return NULL; }
    Expr *e = expr_new(N_CALL);
    if (!e) return NULL;
    e->op = fid;
    while (1) {
      Expr *a = parse_expr(p);
      if (!a) { expr_free(e); return NULL; }
      if (e->nchild < 4) e->child[e->nchild] = a;
      e->nchild++;
      if (!take(p, ',')) break;
    }
    if (!take(p, ')')) { perr(p, "expected ')' after %s arguments", name); expr_free(e); return NULL; }
    return e;
  }
  int v = var_id(name);
  if (v >= 0) {
    Expr *e = expr_new(N_VAR);
    if (e) e->var = v;
    return e;
  }
  if (name[0] == 'u' && name[1] == '_') {
    Expr *e = expr_new(N_UNIFORM);
    if (e) { strncpy(e->name, name, sizeof e->name - 1); e->name[sizeof e->name - 1] = '\0'; }
    return e;
  }
  perr(p, "unknown identifier '%s' in shader", name);
  return NULL;
}
static Expr *parse_postfix(Parser *p) {
  Expr *e = parse_primary(p);
  if (!e) return NULL;
  while (1) {
    skip_ws(p);
    if (p->src[p->pos] != '.') break;
    p->pos++;
    char sw[8];
    size_t n = 0;
    while (p->src[p->pos] && strchr("xyzwrgba", p->src[p->pos]) && n + 1 < sizeof sw) {
      sw[n++] = p->src[p->pos++];
    }
    if (n == 0) { perr(p, "expected a swizzle after '.'"); expr_free(e); return NULL; }
    sw[n] = 0;
    Expr *s = expr_new(N_SWIZZLE);
    if (!s) { expr_free(e); return NULL; }
    for (size_t i = 0; i < n; i++) {
      char ch = sw[i];
      int idx = ch == 'x' || ch == 'r' ? 0 : ch == 'y' || ch == 'g' ? 1 : ch == 'z' || ch == 'b' ? 2 : 3;
      if (i < 4) s->swizzle[i] = idx;
    }
    s->nswizzle = (int)n;
    s->child[0] = e;
    s->nchild = 1;
    e = s;
  }
  return e;
}
static Expr *parse_unary(Parser *p) {
  int c = peek(p);
  if (c == '-') {
    p->pos++;
    Expr *a = parse_unary(p);
    if (!a) return NULL;
    Expr *e = expr_new(N_UNARY);
    if (!e) { expr_free(a); return NULL; }
    e->op = '-';
    e->child[0] = a;
    e->nchild = 1;
    return e;
  }
  if (c == '+') { p->pos++; return parse_unary(p); }
  return parse_postfix(p);
}
static Expr *parse_binary(Parser *p, int min_prec) {
  Expr *lhs = parse_unary(p);
  if (!lhs) return NULL;
  while (1) {
    int c = peek(p);
    int prec = c == '*' || c == '/' || c == '%' ? 3 : c == '+' || c == '-' ? 2 : 0;
    if (prec < min_prec || prec == 0) break;
    p->pos++;
    Expr *rhs = parse_binary(p, prec + 1);
    if (!rhs) { expr_free(lhs); return NULL; }
    Expr *e = expr_new(N_BINARY);
    if (!e) { expr_free(lhs); expr_free(rhs); return NULL; }
    e->op = c;
    e->child[0] = lhs;
    e->child[1] = rhs;
    e->nchild = 2;
    lhs = e;
  }
  return lhs;
}
static Expr *parse_expr(Parser *p) { return parse_binary(p, 0); }

struct PgxShader {
  int builtin; /* >=0 builtin index, -1 custom */
  Expr *root;
  struct { char name[32]; double value; } uniforms[PGX_MAX_UNIFORMS];
  int nuniforms;
};
static const char *builtin_names[] = {"identity", "invert", "grayscale", "sepia", "threshold", NULL};
bool pgx_shader_is_builtin(const char *name) {
  if (!name) return false;
  for (int i = 0; builtin_names[i]; i++)
    if (strcmp(name, builtin_names[i]) == 0) return true;
  return false;
}
PgxShader *pgx_shader_compile(const char *source) {
  if (!source || !*source) { pgx_set_error("shader source is empty"); return NULL; }
  PgxShader *sh = (PgxShader *)calloc(1, sizeof *sh);
  if (!sh) { pgx_set_error("out of memory"); return NULL; }
  sh->builtin = -1;
  for (int i = 0; builtin_names[i]; i++)
    if (strcmp(source, builtin_names[i]) == 0) { sh->builtin = i; return sh; }
  Parser p;
  memset(&p, 0, sizeof p);
  p.src = source;
  Expr *root = parse_expr(&p);
  if (!root) {
    free(sh);
    pgx_set_error("shader compile error: %s", p.err[0] ? p.err : "invalid expression");
    return NULL;
  }
  if (peek(&p) != 0) {
    expr_free(root);
    free(sh);
    pgx_set_error("shader compile error: trailing input at offset %zu", p.pos);
    return NULL;
  }
  sh->root = root;
  return sh;
}
void pgx_shader_free(PgxShader *sh) {
  if (sh) { expr_free(sh->root); free(sh); }
}
bool pgx_shader_set_uniform(PgxShader *sh, const char *name, double value) {
  if (!sh || !name || name[0] != 'u' || name[1] != '_') {
    pgx_set_error("shader uniforms must be named u_<name>");
    return false;
  }
  for (int i = 0; i < sh->nuniforms; i++)
    if (strcmp(sh->uniforms[i].name, name) == 0) { sh->uniforms[i].value = value; return true; }
  if (sh->nuniforms >= PGX_MAX_UNIFORMS) { pgx_set_error("too many shader uniforms"); return false; }
  strncpy(sh->uniforms[sh->nuniforms].name, name, sizeof sh->uniforms[0].name - 1);
  sh->uniforms[sh->nuniforms].value = value;
  sh->nuniforms++;
  return true;
}

/* ---- evaluation ------------------------------------------------------------ */
typedef struct { float v[4]; int n; } SVal;
typedef struct {
  double u, v, time, res_x, res_y;
  double in_color[4];
  const PgxShader *sh;
} EvalCtx;
static double clampd(double x, double lo, double hi) { return x < lo ? lo : x > hi ? hi : x; }
static double comp(const SVal *a, int i) { return a->n <= 0 ? 0.0 : (i < a->n ? a->v[i] : a->v[a->n - 1]); }
static bool eval_expr(Expr *e, EvalCtx *ctx, SVal *out) {
  switch (e->kind) {
    case N_NUM:
      out->v[0] = (float)e->num; out->n = 1; return true;
    case N_VAR:
      if (e->var == 0) { out->v[0] = (float)ctx->u; out->v[1] = (float)ctx->v; out->n = 2; }
      else if (e->var == 1) {
        for (int i = 0; i < 4; i++) out->v[i] = (float)ctx->in_color[i];
        out->n = 4;
      } else if (e->var == 2) { out->v[0] = (float)ctx->time; out->n = 1; }
      else { out->v[0] = (float)ctx->res_x; out->v[1] = (float)ctx->res_y; out->n = 2; }
      return true;
    case N_UNIFORM: {
      for (int i = 0; i < ctx->sh->nuniforms; i++)
        if (strcmp(ctx->sh->uniforms[i].name, e->name) == 0) {
          out->v[0] = (float)ctx->sh->uniforms[i].value; out->n = 1; return true;
        }
      out->v[0] = 0.0f; out->n = 1; return true; /* unset uniforms read as 0 */
    }
    case N_UNARY: {
      SVal a; if (!eval_expr(e->child[0], ctx, &a)) return false;
      for (int i = 0; i < a.n; i++) a.v[i] = -a.v[i];
      *out = a; return true;
    }
    case N_BINARY: {
      SVal a, b;
      if (!eval_expr(e->child[0], ctx, &a) || !eval_expr(e->child[1], ctx, &b)) return false;
      int n = a.n > b.n ? a.n : b.n;
      for (int i = 0; i < n; i++) {
        double av = comp(&a, i), bv = comp(&b, i);
        switch (e->op) {
          case '+': out->v[i] = (float)(av + bv); break;
          case '-': out->v[i] = (float)(av - bv); break;
          case '*': out->v[i] = (float)(av * bv); break;
          case '/': out->v[i] = (float)(bv != 0.0 ? av / bv : 0.0); break;
          case '%': out->v[i] = (float)(bv != 0.0 ? fmod(av, bv) : 0.0); break;
          default: out->v[i] = 0.0f; break;
        }
      }
      out->n = n; return true;
    }
    case N_SWIZZLE: {
      SVal a; if (!eval_expr(e->child[0], ctx, &a)) return false;
      for (int i = 0; i < e->nswizzle; i++) out->v[i] = (float)comp(&a, e->swizzle[i]);
      out->n = e->nswizzle; return true;
    }
    case N_CTOR: {
      int total = 0;
      for (int i = 0; i < e->nchild; i++) {
        SVal a; if (!eval_expr(e->child[i], ctx, &a)) return false;
        for (int k = 0; k < a.n && total < 4; k++) out->v[total++] = a.v[k];
      }
      if (total == 1 && e->op > 1) {
        /* single scalar broadcasts, as in GLSL vec4(1.0) */
        float v0 = out->v[0];
        for (int i = 1; i < e->op; i++) out->v[i] = v0;
        total = e->op;
      }
      if (total != e->op) return false;
      out->n = total; return true;
    }
    case N_CALL: {
      SVal a[4];
      for (int i = 0; i < e->nchild; i++)
        if (!eval_expr(e->child[i], ctx, &a[i])) return false;
      switch (e->op) {
        case FN_SIN: case FN_COS: case FN_TAN: case FN_SQRT: case FN_ABS:
        case FN_FLOOR: case FN_CEIL: case FN_SIGN: {
          for (int i = 0; i < a[0].n; i++) {
            double x = a[0].v[i];
            double r = e->op == FN_SIN ? sin(x) : e->op == FN_COS ? cos(x) :
                       e->op == FN_TAN ? tan(x) : e->op == FN_SQRT ? (x < 0 ? 0.0 : sqrt(x)) :
                       e->op == FN_ABS ? fabs(x) : e->op == FN_FLOOR ? floor(x) :
                       e->op == FN_CEIL ? ceil(x) : (x > 0 ? 1.0 : x < 0 ? -1.0 : 0.0);
            out->v[i] = (float)r;
          }
          out->n = a[0].n; return true;
        }
        case FN_FRACT:
          for (int i = 0; i < a[0].n; i++) out->v[i] = (float)(a[0].v[i] - floor(a[0].v[i]));
          out->n = a[0].n; return true;
        case FN_MIN: case FN_MAX: case FN_MOD: case FN_POW: {
          int n = a[0].n > a[1].n ? a[0].n : a[1].n;
          for (int i = 0; i < n; i++) {
            double x = comp(&a[0], i), y = comp(&a[1], i);
            out->v[i] = (float)(e->op == FN_MIN ? fmin(x, y) : e->op == FN_MAX ? fmax(x, y) :
                                e->op == FN_MOD ? (y != 0 ? fmod(x, y) : 0.0) : pow(x, y));
          }
          out->n = n; return true;
        }
        case FN_CLAMP: {
          int n = a[0].n;
          for (int i = 0; i < n; i++) out->v[i] = (float)clampd(a[0].v[i], comp(&a[1], i), comp(&a[2], i));
          out->n = n; return true;
        }
        case FN_MIX: {
          int n = a[0].n > a[1].n ? a[0].n : a[1].n;
          for (int i = 0; i < n; i++)
            out->v[i] = (float)(comp(&a[0], i) + (comp(&a[1], i) - comp(&a[0], i)) * comp(&a[2], i));
          out->n = n; return true;
        }
        case FN_SMOOTHSTEP: {
          int n = a[2].n;
          for (int i = 0; i < n; i++) {
            double t = clampd((comp(&a[2], i) - comp(&a[0], i)) / (comp(&a[1], i) - comp(&a[0], i)), 0.0, 1.0);
            out->v[i] = (float)(t * t * (3.0 - 2.0 * t));
          }
          out->n = n; return true;
        }
        case FN_STEP: {
          int n = a[1].n;
          for (int i = 0; i < n; i++) out->v[i] = comp(&a[1], i) < comp(&a[0], i) ? 0.0f : 1.0f;
          out->n = n; return true;
        }
        case FN_LENGTH: {
          double s = 0.0;
          for (int i = 0; i < a[0].n; i++) s += (double)a[0].v[i] * a[0].v[i];
          out->v[0] = (float)sqrt(s); out->n = 1; return true;
        }
        case FN_DOT: {
          double s = 0.0;
          int n = a[0].n < a[1].n ? a[0].n : a[1].n;
          for (int i = 0; i < n; i++) s += (double)a[0].v[i] * a[1].v[i];
          out->v[0] = (float)s; out->n = 1; return true;
        }
      }
      return false;
    }
  }
  return false;
}
static int clamp_byte(double v) {
  if (v < 0.0) return 0;
  if (v > 1.0) return 255;
  return (int)(v * 255.0 + 0.5);
}
bool pgx_shader_apply(const PgxImage *in, PgxImage *out, const PgxShader *sh, double time) {
  if (!in || !out || !sh) { pgx_set_error("nil image or shader in shader apply"); return false; }
  if (in->w != out->w || in->h != out->h) {
    pgx_set_error("shader images must have the same size (%dx%d vs %dx%d)", in->w, in->h, out->w, out->h);
    return false;
  }
  for (int y = 0; y < in->h; y++)
    for (int x = 0; x < in->w; x++) {
      pgx_color src = in->px[(size_t)y * in->w + x];
      double r = pgx_red(src) / 255.0, g = pgx_green(src) / 255.0;
      double b = pgx_blue(src) / 255.0, a = pgx_alpha(src) / 255.0;
      double cr = r, cg = g, cb = b, ca = a;
      if (sh->builtin >= 0) {
        switch (sh->builtin) {
          case 0: break; /* identity */
          case 1: cr = 1 - r; cg = 1 - g; cb = 1 - b; break;
          case 2: { double lum = 0.299 * r + 0.587 * g + 0.114 * b; cr = cg = cb = lum; } break;
          case 3: cr = 0.393 * r + 0.769 * g + 0.189 * b; cg = 0.349 * r + 0.686 * g + 0.168 * b;
                  cb = 0.272 * r + 0.534 * g + 0.131 * b; break;
          case 4: { double lum = 0.299 * r + 0.587 * g + 0.114 * b; cr = cg = cb = lum >= 0.5 ? 1.0 : 0.0; } break;
        }
      } else {
        EvalCtx ctx;
        ctx.u = (x + 0.5) / in->w;
        ctx.v = (y + 0.5) / in->h;
        ctx.time = time;
        ctx.res_x = in->w;
        ctx.res_y = in->h;
        ctx.in_color[0] = r; ctx.in_color[1] = g; ctx.in_color[2] = b; ctx.in_color[3] = a;
        ctx.sh = sh;
        SVal res;
        if (!eval_expr(sh->root, &ctx, &res)) {
          pgx_set_error("shader evaluation failed at pixel (%d,%d)", x, y);
          return false;
        }
        cr = comp(&res, 0);
        cg = res.n >= 2 ? res.v[1] : cr;
        cb = res.n >= 3 ? res.v[2] : cr;
        ca = res.n >= 4 ? res.v[3] : a;
      }
      out->px[(size_t)y * out->w + x] = pgx_rgba(clamp_byte(cr), clamp_byte(cg), clamp_byte(cb), clamp_byte(ca));
    }
  pgx_stats_note_pixels((long long)in->w * in->h);
  return true;
}
