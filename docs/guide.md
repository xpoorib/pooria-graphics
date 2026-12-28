# POORIA Graphics guide

POORIA Graphics is the shared graphics foundation for POORIA programs.
It ships one **tested** backend — a dependency-free C11 software
rasterizer — behind a stable POORIA API. OpenGL, Vulkan and WebGPU
backends are planned; until they are implemented and tested they are
reported as unavailable and never silently substituted.

## Backends

```pooria
use Graphics.

Graphics.version()                        # "0.1.0"
Graphics.backends()                       # ["software"]
Graphics.backend_available("opengl")      # false (planned, not built)
Graphics.backend_capabilities("software")
# {"2d": 1, "3d": 1, "shaders": 1, "offscreen": 1, "image_io": 1, "depth": 1}
```

`backend_capabilities` raises a catchable `value` error for unknown
backends. The registry in `native/pgx_core.c` is the single source of
truth: add a backend there only after its tests pass.

## Colours

Colours are `Int` values in `0xRRGGBBAA` form — the same packing as
pooria-game, so colours can be shared between frameworks.

```pooria
use Color.

let sky be Color.rgb(102, 191, 255).
let half_red be Color.with_alpha(Color.RED, 128).
let blended be Color.mix(Color.BLACK, Color.WHITE, 0.25).
let sunset be Color.hsv(30.0, 0.8, 1.0).
```

## 2D canvas

A `Canvas` is a software render target: draw into it, inspect pixels
with `Canvas.pixel`, export with `Canvas.save_image` (PPM, BMP or PNG)
or convert with `Canvas.to_image`.

```pooria
use Canvas.
use Color.
use Gradient.

let cv be Canvas.make(480, 320).
Canvas.clear(cv, Color.NAVY).
let sky be Gradient.two(Color.NAVY, Color.SKY).
Canvas.gradient_rect(cv, 0.0, 0.0, 480.0, 120.0, 0.0, 0.0, 480.0, 120.0, sky).
Canvas.circle(cv, 240.0, 90.0, 40.0, Color.YELLOW).
Canvas.text_center(cv, "Hello, graphics!", 240.0, 200.0, 20.0, Color.WHITE).
Canvas.save_image(cv, "hello.png").
```

State — transform, clip, blend mode, fill/stroke, line width — is
stacked with `Canvas.save` / `Canvas.restore`. User space is y-down;
`Canvas.rotate` takes clockwise degrees. Blend modes: `over`
(default), `replace`, `add`, `multiply`, `screen`.

## Images and textures

`Image` is a CPU RGBA buffer with fill, invert, grayscale, threshold,
flip, blur, blend, crop, resize and histogram. Files: PPM (P6/P3) and
BMP (24/32-bit) load and save; PNG **export** works (stored DEFLATE),
PNG decoding raises an `io` error until a decoder lands.

`Texture` wraps an image with a sampling filter (`nearest` or
`bilinear`) and a repeat flag for `Canvas.draw_texture`.

## Paths, gradients and fonts

`Path` builds move/line/quadratic/cubic/close paths and flattens them
for `Canvas.draw_path` / `Canvas.stroke_path`. `Gradient` is a
multi-stop colour ramp; `Canvas.gradient_rect` samples it along a
user-space axis. `Font` is the built-in dependency-free 5×7 stroke
font (printable ASCII); `Canvas.text` strokes glyphs as lines, so
text scales without a raster atlas.

## Shaders

A `Shader` is a built-in effect (`identity`, `invert`, `grayscale`,
`sepia`, `threshold`) or a compiled expression:

```pooria
use Shader.
use Image.

let wave be Shader.compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 12.566 + time)), color.a)").
Shader.apply_image(img, wave, 1.25).
```

Expressions have `uv`, `color`, `time`, `iResolution` and `u_*`
uniforms (set with `Shader.set_uniform`), vector constructors,
swizzles and the usual math functions.

## 3D

`Mesh` builds triangle soup (cube, quad, cylinder, transforms),
`Camera3` is a perspective camera, `Material` carries colour,
diffuse/ambient and wireframe/cull flags, and `Light` is directional
or point. `RenderTarget` is a depth-buffered offscreen target:

```pooria
use Mesh.
use Camera3.
use Material.
use Light.
use RenderTarget.
use Vec3.
use Color.

let target be RenderTarget.make(480, 360).
RenderTarget.clear(target, Color.BLACK).
let cam be Camera3.at(Vec3.make(2.2, 1.4, 3.4), Vec3.make(0.0, 0.0, 0.0)).
let key be Light.directional(0xFFFFFFFF, 1.0, Vec3.make(0.3, 0.8, 0.6)).
RenderTarget.render(target, Mesh.cube(1.6), cam, Material.shaded(Color.BLUE), [key]).
RenderTarget.save_image(target, "cube.png").
```

The pipeline is software: perspective-correct Gouraud shading,
backface culling, depth testing and wireframe.

## Lifecycle and profiling

Handles are generation-checked `Int`s. Disposing a resource
invalidates its handle; using a stale handle raises a catchable
`handle` error. `Graphics.dispose_all()` releases everything
outstanding (useful in tests and shutdown paths).

`Profiler.snapshot()` reads the native counters (draws, pixels,
blits, triangles, shader pixels) and `Profiler.measure` times
POORIA functions:

```pooria
use Profiler.

let result be Profiler.measure("draw", function() as Int
  let cv be Canvas.make(64, 64).
  Canvas.clear(cv, Color.RED).
  return 42.
end).
print(to_text(Profiler.last("draw"))).
```

## Integration with the other POORIA frameworks

- **pooria-game** — game-specific drawing (raylib) stays there; game
  code can use `Color`, `Vec2`, `Vec3`, `Rect`, `Mat4` and `Gradient`
  directly, and export screenshots through `Image`/`Canvas`.
- **pooria-ui** — the retained-mode UI canvas stays there; graphics
  provides the shared colour/math primitives and offscreen export.
- **pooria-xr** — scene/mesh JSON assets can be rendered headlessly
  with `Mesh` + `RenderTarget` before a GPU backend exists.
- **pooria-vision** — image analysis code can load frames with
  `Image.load` and reuse the histogram/blur/threshold operations.

## Building

```sh
make            # build bin/por-pgx (pinned pooria-language + patch)
make test       # C tests, ASan/UBSan, and the POORIA test suite
make examples   # run every example
make bench      # software-backend timings
```

The build follows the pooria-ui precedent: `tools/build.sh` clones
`pooria-language` at a pinned commit, copies `native/pgx_*.c` into
its `src/` and `src/*.pooria` into its `lib/`, applies the reviewable
hook in `tools/patch_language.py`, and runs `make por`. The C core
(`native/pgx_*.c` minus `pgx_native.c`) builds standalone with plain
gcc — no cmake, no GPU, no network beyond the pinned checkout.
