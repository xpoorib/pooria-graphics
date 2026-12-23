#include "pgx.h"
#include "pgx_internal.h"
#include <math.h>
#include <string.h>

/* Stroke font on a 5x7 unit grid, y down, top = 0. Generated
 * by tools/gen_font.py from stroke definitions; do not hand-edit
 * the table without regenerating. Unsupported code points are
 * drawn as '?' and measure as one advance. */

typedef struct { unsigned char ch; int n; const float *seg; } PgxGlyph;

static const float g_21[] = {2.0f, 0.0f, 2.0f, 4.0f, 2.0f, 5.5f, 2.0f, 6.5f};
static const float g_22[] = {1.0f, 0.5f, 1.0f, 2.0f, 3.0f, 0.5f, 3.0f, 2.0f};
static const float g_23[] = {1.0f, 0.0f, 1.0f, 6.0f, 3.0f, 0.0f, 3.0f, 6.0f, 0.0f, 2.0f, 4.0f, 2.0f, 0.0f, 4.0f, 4.0f, 4.0f};
static const float g_24[] = {2.0f, 0.0f, 2.0f, 6.0f, 3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 3.0f, 0.0f, 3.0f, 1.0f, 4.0f, 1.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 6.0f, 4.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f};
static const float g_25[] = {4.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.0f, 2.0f, 2.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 0.0f, 2.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 6.0f, 4.0f, 6.0f, 2.0f, 6.0f, 2.0f, 6.0f, 2.0f, 4.0f};
static const float g_26[] = {1.0f, 1.0f, 3.0f, 1.0f, 3.0f, 1.0f, 4.0f, 2.0f, 4.0f, 2.0f, 4.0f, 4.0f, 4.0f, 4.0f, 3.0f, 5.0f, 3.0f, 5.0f, 1.0f, 5.0f, 1.0f, 5.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 2.0f, 0.0f, 2.0f, 1.0f, 1.0f, 0.0f, 3.0f, 4.0f, 3.0f};
static const float g_27[] = {2.0f, 0.5f, 2.0f, 2.0f};
static const float g_28[] = {4.0f, 0.0f, 3.0f, 1.0f, 3.0f, 1.0f, 3.0f, 5.0f, 3.0f, 5.0f, 4.0f, 6.0f};
static const float g_29[] = {0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 5.0f, 1.0f, 5.0f, 0.0f, 6.0f};
static const float g_2a[] = {0.0f, 0.0f, 4.0f, 6.0f, 4.0f, 0.0f, 0.0f, 6.0f, 2.0f, 0.0f, 2.0f, 6.0f};
static const float g_2b[] = {2.0f, 0.0f, 2.0f, 6.0f, 0.0f, 3.0f, 4.0f, 3.0f};
static const float g_2c[] = {2.0f, 4.0f, 2.0f, 5.5f, 2.0f, 5.5f, 1.0f, 6.0f};
static const float g_2d[] = {0.0f, 3.0f, 4.0f, 3.0f};
static const float g_2e[] = {2.0f, 5.5f, 2.0f, 6.5f};
static const float g_2f[] = {4.0f, 0.0f, 0.0f, 6.0f};
static const float g_30[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f};
static const float g_31[] = {2.0f, 0.0f, 2.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 1.0f, 1.0f, 2.0f, 0.0f};
static const float g_32[] = {4.0f, 1.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 2.0f, 0.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 6.0f, 4.0f, 6.0f, 0.0f, 6.0f};
static const float g_33[] = {0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 2.0f, 4.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f};
static const float g_34[] = {3.0f, 0.0f, 3.0f, 6.0f, 0.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 0.0f};
static const float g_35[] = {4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f};
static const float g_36[] = {3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 3.0f, 4.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 0.0f, 3.0f};
static const float g_37[] = {0.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 2.0f, 6.0f};
static const float g_38[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 2.0f, 4.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 1.0f, 3.0f, 1.0f, 3.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 4.0f, 0.0f, 4.0f, 1.0f, 3.0f};
static const float g_39[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 3.0f, 3.0f, 3.0f};
static const float g_3b[] = {2.0f, 1.0f, 2.0f, 2.0f, 2.0f, 4.0f, 2.0f, 5.5f, 2.0f, 5.5f, 1.0f, 6.0f};
static const float g_3c[] = {4.0f, 1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 4.0f, 5.0f};
static const float g_3d[] = {0.0f, 2.0f, 4.0f, 2.0f, 0.0f, 4.0f, 4.0f, 4.0f};
static const float g_3e[] = {0.0f, 1.0f, 4.0f, 3.0f, 4.0f, 3.0f, 0.0f, 5.0f};
static const float g_3f[] = {4.0f, 1.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 1.0f, 3.0f, 1.0f, 3.0f, 2.0f, 3.0f, 2.0f, 5.5f, 2.0f, 6.5f};
static const float g_40[] = {1.0f, 1.0f, 3.0f, 1.0f, 3.0f, 1.0f, 4.0f, 2.0f, 4.0f, 2.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 2.0f, 0.0f, 2.0f, 1.0f, 1.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 4.0f, 3.0f, 4.0f, 2.0f, 4.0f};
static const float g_41[] = {0.0f, 6.0f, 2.0f, 0.0f, 2.0f, 0.0f, 4.0f, 6.0f, 1.0f, 3.0f, 3.0f, 3.0f};
static const float g_42[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 3.0f, 3.0f, 3.0f, 3.0f, 0.0f, 3.0f, 0.0f, 3.0f, 3.5f, 3.0f, 3.5f, 3.0f, 3.5f, 6.0f, 3.5f, 6.0f, 0.0f, 6.0f};
static const float g_43[] = {4.0f, 1.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f};
static const float g_44[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.5f, 4.0f, 1.5f, 4.0f, 4.5f, 4.0f, 4.5f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f};
static const float g_45[] = {4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 6.0f, 4.0f, 6.0f, 0.0f, 3.0f, 3.0f, 3.0f};
static const float g_46[] = {4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 3.0f, 3.0f, 3.0f};
static const float g_47[] = {4.0f, 1.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f, 4.0f, 3.0f, 2.5f, 3.0f};
static const float g_48[] = {0.0f, 0.0f, 0.0f, 6.0f, 4.0f, 0.0f, 4.0f, 6.0f, 0.0f, 3.0f, 4.0f, 3.0f};
static const float g_49[] = {1.0f, 0.0f, 3.0f, 0.0f, 2.0f, 0.0f, 2.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f};
static const float g_4a[] = {4.0f, 0.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 1.0f, 0.0f, 3.0f, 0.0f};
static const float g_4b[] = {0.0f, 0.0f, 0.0f, 6.0f, 4.0f, 0.0f, 0.0f, 3.5f, 0.0f, 3.5f, 4.0f, 6.0f};
static const float g_4c[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 6.0f, 4.0f, 6.0f};
static const float g_4d[] = {0.0f, 6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 4.0f, 0.0f, 4.0f, 0.0f, 4.0f, 6.0f};
static const float g_4e[] = {0.0f, 6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 6.0f, 4.0f, 6.0f, 4.0f, 0.0f};
static const float g_4f[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f};
static const float g_50[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 3.0f, 3.0f, 3.0f, 3.0f, 0.0f, 3.0f};
static const float g_51[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3.0f, 4.5f, 4.5f, 6.0f};
static const float g_52[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 3.0f, 3.0f, 3.0f, 3.0f, 0.0f, 3.0f, 1.5f, 3.0f, 4.0f, 6.0f};
static const float g_53[] = {4.0f, 1.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 1.0f, 4.0f, 1.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 6.0f, 4.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f};
static const float g_54[] = {0.0f, 0.0f, 4.0f, 0.0f, 2.0f, 0.0f, 2.0f, 6.0f};
static const float g_55[] = {0.0f, 0.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 0.0f};
static const float g_56[] = {0.0f, 0.0f, 2.0f, 6.0f, 2.0f, 6.0f, 4.0f, 0.0f};
static const float g_57[] = {0.0f, 0.0f, 1.0f, 6.0f, 1.0f, 6.0f, 2.0f, 3.5f, 2.0f, 3.5f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 0.0f};
static const float g_58[] = {0.0f, 0.0f, 4.0f, 6.0f, 4.0f, 0.0f, 0.0f, 6.0f};
static const float g_59[] = {0.0f, 0.0f, 2.0f, 3.0f, 4.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 6.0f};
static const float g_5a[] = {0.0f, 6.0f, 4.0f, 0.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 6.0f, 4.0f, 6.0f};
static const float g_5b[] = {2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 6.0f, 2.0f, 6.0f};
static const float g_5c[] = {0.0f, 0.0f, 4.0f, 6.0f};
static const float g_5d[] = {0.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.0f, 6.0f, 2.0f, 6.0f, 0.0f, 6.0f};
static const float g_5e[] = {0.0f, 6.0f, 2.0f, 0.0f, 2.0f, 0.0f, 4.0f, 6.0f};
static const float g_5f[] = {0.0f, 6.0f, 4.0f, 6.0f};
static const float g_60[] = {1.0f, 1.0f, 3.0f, 0.5f};
static const float g_61[] = {4.0f, 0.0f, 4.0f, 6.0f, 4.0f, 2.0f, 1.0f, 2.0f, 1.0f, 2.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 3.0f};
static const float g_62[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f};
static const float g_63[] = {4.0f, 2.0f, 3.0f, 1.0f, 3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 4.0f, 0.0f, 4.0f, 1.0f, 5.0f, 1.0f, 5.0f, 3.0f, 5.0f, 3.0f, 5.0f, 4.0f, 4.0f};
static const float g_64[] = {4.0f, 0.0f, 4.0f, 6.0f, 4.0f, 4.0f, 3.0f, 5.0f, 3.0f, 5.0f, 1.0f, 5.0f, 1.0f, 5.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 2.0f, 0.0f, 2.0f, 1.0f, 1.0f, 1.0f, 1.0f, 3.0f, 1.0f, 3.0f, 1.0f, 4.0f, 2.0f};
static const float g_65[] = {4.0f, 2.0f, 3.0f, 1.0f, 3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 4.0f, 0.0f, 4.0f, 1.0f, 5.0f, 1.0f, 5.0f, 3.0f, 5.0f, 3.0f, 5.0f, 4.0f, 4.0f, 0.0f, 3.0f, 4.0f, 3.0f};
static const float g_66[] = {3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 6.0f, 0.0f, 3.0f, 3.0f, 3.0f};
static const float g_67[] = {1.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 3.0f, 4.0f, 3.0f, 3.0f, 4.0f, 3.0f, 4.0f, 1.0f, 4.0f, 1.0f, 4.0f, 0.0f, 3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 4.0f, 3.0f, 4.0f, 6.0f, 4.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 1.0f, 6.0f, 1.0f, 6.0f, 0.0f, 5.0f};
static const float g_68[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 6.0f};
static const float g_69[] = {2.0f, 0.0f, 2.0f, 1.0f, 2.0f, 2.0f, 2.0f, 6.0f};
static const float g_6a[] = {3.0f, 0.0f, 3.0f, 1.0f, 3.0f, 2.0f, 3.0f, 5.0f, 3.0f, 5.0f, 2.0f, 6.0f, 2.0f, 6.0f, 0.0f, 6.0f};
static const float g_6b[] = {0.0f, 0.0f, 0.0f, 6.0f, 4.0f, 2.0f, 0.0f, 3.5f, 0.0f, 3.5f, 4.0f, 6.0f};
static const float g_6c[] = {2.0f, 0.0f, 2.0f, 6.0f};
static const float g_6d[] = {0.0f, 2.0f, 0.0f, 6.0f, 0.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 6.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 6.0f};
static const float g_6e[] = {0.0f, 2.0f, 0.0f, 6.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 6.0f};
static const float g_6f[] = {1.0f, 1.0f, 3.0f, 1.0f, 3.0f, 1.0f, 4.0f, 2.0f, 4.0f, 2.0f, 4.0f, 4.0f, 4.0f, 4.0f, 3.0f, 5.0f, 3.0f, 5.0f, 1.0f, 5.0f, 1.0f, 5.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 2.0f, 0.0f, 2.0f, 1.0f, 1.0f};
static const float g_70[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f};
static const float g_71[] = {0.0f, 0.0f, 0.0f, 6.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 5.0f, 4.0f, 5.0f, 3.0f, 6.0f, 3.0f, 6.0f, 0.0f, 6.0f, 4.0f, 4.0f, 4.0f, 6.0f};
static const float g_72[] = {0.0f, 1.0f, 0.0f, 6.0f, 0.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 6.0f};
static const float g_73[] = {4.0f, 2.0f, 3.0f, 1.0f, 3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 4.0f, 0.0f, 4.0f, 1.0f, 5.0f, 1.0f, 5.0f, 3.0f, 5.0f, 3.0f, 5.0f, 4.0f, 4.0f};
static const float g_74[] = {2.0f, 0.0f, 2.0f, 6.0f, 0.0f, 2.0f, 4.0f, 2.0f, 2.0f, 6.0f, 4.0f, 6.0f};
static const float g_75[] = {0.0f, 1.0f, 0.0f, 5.0f, 0.0f, 5.0f, 1.0f, 6.0f, 1.0f, 6.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 5.0f, 4.0f, 5.0f, 4.0f, 1.0f};
static const float g_76[] = {0.0f, 1.0f, 2.0f, 6.0f, 2.0f, 6.0f, 4.0f, 1.0f};
static const float g_77[] = {0.0f, 1.0f, 1.0f, 6.0f, 1.0f, 6.0f, 2.0f, 4.0f, 2.0f, 4.0f, 3.0f, 6.0f, 3.0f, 6.0f, 4.0f, 1.0f};
static const float g_78[] = {0.0f, 1.0f, 4.0f, 6.0f, 4.0f, 1.0f, 0.0f, 6.0f};
static const float g_79[] = {0.0f, 1.0f, 2.0f, 4.0f, 4.0f, 1.0f, 2.0f, 4.0f, 2.0f, 4.0f, 2.0f, 6.0f};
static const float g_7a[] = {0.0f, 6.0f, 4.0f, 1.0f, 4.0f, 1.0f, 0.0f, 1.0f, 0.0f, 6.0f, 4.0f, 6.0f};
static const float g_7b[] = {2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 2.0f, 3.0f, 2.0f, 3.0f, 2.0f, 6.0f, 2.0f, 6.0f, 0.0f, 6.0f};
static const float g_7c[] = {2.0f, 0.0f, 2.0f, 6.0f};
static const float g_7d[] = {0.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.0f, 3.0f, 2.0f, 3.0f, 4.0f, 3.0f, 4.0f, 3.0f, 4.0f, 6.0f, 4.0f, 6.0f, 2.0f, 6.0f};
static const float g_7e[] = {0.0f, 3.0f, 1.0f, 2.0f, 1.0f, 2.0f, 2.0f, 3.0f, 2.0f, 3.0f, 3.0f, 2.0f, 3.0f, 2.0f, 4.0f, 3.0f};
static const PgxGlyph glyphs[] = {
  { 32, 0, NULL },
  { 33, 2, &g_21[0] },
  { 34, 2, &g_22[0] },
  { 35, 4, &g_23[0] },
  { 36, 11, &g_24[0] },
  { 37, 9, &g_25[0] },
  { 38, 9, &g_26[0] },
  { 39, 1, &g_27[0] },
  { 40, 3, &g_28[0] },
  { 41, 3, &g_29[0] },
  { 42, 3, &g_2a[0] },
  { 43, 2, &g_2b[0] },
  { 44, 2, &g_2c[0] },
  { 45, 1, &g_2d[0] },
  { 46, 1, &g_2e[0] },
  { 47, 1, &g_2f[0] },
  { 48, 8, &g_30[0] },
  { 49, 3, &g_31[0] },
  { 50, 8, &g_32[0] },
  { 51, 8, &g_33[0] },
  { 52, 3, &g_34[0] },
  { 53, 7, &g_35[0] },
  { 54, 9, &g_36[0] },
  { 55, 2, &g_37[0] },
  { 56, 16, &g_38[0] },
  { 57, 9, &g_39[0] },
  { 59, 3, &g_3b[0] },
  { 60, 2, &g_3c[0] },
  { 61, 2, &g_3d[0] },
  { 62, 2, &g_3e[0] },
  { 63, 7, &g_3f[0] },
  { 64, 11, &g_40[0] },
  { 65, 3, &g_41[0] },
  { 66, 7, &g_42[0] },
  { 67, 7, &g_43[0] },
  { 68, 6, &g_44[0] },
  { 69, 4, &g_45[0] },
  { 70, 3, &g_46[0] },
  { 71, 8, &g_47[0] },
  { 72, 3, &g_48[0] },
  { 73, 3, &g_49[0] },
  { 74, 5, &g_4a[0] },
  { 75, 3, &g_4b[0] },
  { 76, 2, &g_4c[0] },
  { 77, 4, &g_4d[0] },
  { 78, 3, &g_4e[0] },
  { 79, 8, &g_4f[0] },
  { 80, 4, &g_50[0] },
  { 81, 9, &g_51[0] },
  { 82, 5, &g_52[0] },
  { 83, 11, &g_53[0] },
  { 84, 2, &g_54[0] },
  { 85, 5, &g_55[0] },
  { 86, 2, &g_56[0] },
  { 87, 4, &g_57[0] },
  { 88, 2, &g_58[0] },
  { 89, 3, &g_59[0] },
  { 90, 3, &g_5a[0] },
  { 91, 3, &g_5b[0] },
  { 92, 1, &g_5c[0] },
  { 93, 3, &g_5d[0] },
  { 94, 2, &g_5e[0] },
  { 95, 1, &g_5f[0] },
  { 96, 1, &g_60[0] },
  { 97, 8, &g_61[0] },
  { 98, 6, &g_62[0] },
  { 99, 7, &g_63[0] },
  { 100, 8, &g_64[0] },
  { 101, 8, &g_65[0] },
  { 102, 4, &g_66[0] },
  { 103, 12, &g_67[0] },
  { 104, 4, &g_68[0] },
  { 105, 2, &g_69[0] },
  { 106, 4, &g_6a[0] },
  { 107, 3, &g_6b[0] },
  { 108, 1, &g_6c[0] },
  { 109, 6, &g_6d[0] },
  { 110, 4, &g_6e[0] },
  { 111, 8, &g_6f[0] },
  { 112, 6, &g_70[0] },
  { 113, 7, &g_71[0] },
  { 114, 4, &g_72[0] },
  { 115, 7, &g_73[0] },
  { 116, 3, &g_74[0] },
  { 117, 5, &g_75[0] },
  { 118, 2, &g_76[0] },
  { 119, 4, &g_77[0] },
  { 120, 2, &g_78[0] },
  { 121, 3, &g_79[0] },
  { 122, 3, &g_7a[0] },
  { 123, 5, &g_7b[0] },
  { 124, 1, &g_7c[0] },
  { 125, 5, &g_7d[0] },
  { 126, 4, &g_7e[0] },
  { 0, 0, NULL } };

static const PgxGlyph *find_glyph(unsigned int cp) {
  if (cp < 32u || cp > 126u) return NULL;
  for (int i = 0; glyphs[i].ch; i++)
    if (glyphs[i].ch == (unsigned char)cp) return &glyphs[i];
  return NULL;
}
bool pgx_font_has(unsigned int cp) { return find_glyph(cp) != NULL; }
static int utf8_decode(const char *s, unsigned int *cp) {
  unsigned char c = (unsigned char)s[0];
  if (c < 0x80) { *cp = c; return 1; }
  if ((c & 0xE0) == 0xC0 && (unsigned char)s[1] >= 0x80) {
    *cp = ((c & 0x1F) << 6) | ((unsigned char)s[1] & 0x3F); return 2;
  }
  if ((c & 0xF0) == 0xE0 && (unsigned char)s[1] >= 0x80 && (unsigned char)s[2] >= 0x80) {
    *cp = ((c & 0x0F) << 12) | (((unsigned char)s[1] & 0x3F) << 6) | ((unsigned char)s[2] & 0x3F); return 3;
  }
  if ((c & 0xF8) == 0xF0 && (unsigned char)s[1] >= 0x80 && (unsigned char)s[2] >= 0x80 && (unsigned char)s[3] >= 0x80) {
    *cp = ((c & 0x07) << 18) | (((unsigned char)s[1] & 0x3F) << 12) | (((unsigned char)s[2] & 0x3F) << 6) | ((unsigned char)s[3] & 0x3F); return 4;
  }
  *cp = 0xFFFD; return 1;
}
double pgx_font_text_width(const char *utf8, double size) {
  if (!utf8 || size <= 0.0) return 0.0;
  int n = 0;
  for (const char *p = utf8; *p;) {
    unsigned int cp;
    p += utf8_decode(p, &cp);
    n++;
  }
  return n * 6.0 * (size / 7.0);
}
bool pgx_canvas_text(PgxCanvas *cv, const char *utf8, float x, float y,
                     double size, pgx_color c, int align, float line_width) {
  if (!cv || !utf8) { pgx_set_error("nil canvas or text"); return false; }
  if (size <= 0.0) { pgx_set_error("text size %g is not positive", size); return false; }
  double scale = size / 7.0;
  double total = pgx_font_text_width(utf8, size);
  double start = (double)x;
  if (align == PGX_ALIGN_CENTER) start -= total / 2.0;
  else if (align == PGX_ALIGN_RIGHT) start -= total;
  float width = line_width > 0.0f ? line_width : (float)(size * 0.18);
  if (width < 1.0f) width = 1.0f;
  double pen = start;
  for (const char *p = utf8; *p;) {
    unsigned int cp;
    int adv = utf8_decode(p, &cp);
    const PgxGlyph *g = find_glyph(cp);
    if (!g) g = find_glyph((unsigned int)'?');
    if (g && g->seg)
      for (int i = 0; i < g->n; i++) {
        float ax = (float)(pen + g->seg[i * 4] * scale);
        float ay = (float)((double)y + g->seg[i * 4 + 1] * scale);
        float bx = (float)(pen + g->seg[i * 4 + 2] * scale);
        float by = (float)((double)y + g->seg[i * 4 + 3] * scale);
        pgx_cv_line_device(cv, ax, ay, bx, by, c, width);
      }
    pen += 6.0 * scale;
    p += adv;
  }
  return true;
}
