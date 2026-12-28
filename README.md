# POORIA Graphics

**The official graphics development framework for POORIA.**

POORIA Graphics is the reusable graphics foundation the other POORIA
frameworks build on: a software 2D/3D rasterizer, a vector canvas,
image composition, textures, a vector font, expression shaders,
depth-buffered render targets, and PPM/BMP/PNG export — behind one
consistent POORIA API.

## Status

- **Software backend: implemented and tested** (C11 + libm only).
  2D primitives, paths, gradients, blending, clipping, image ops,
  textures, vector font, expression shaders, 3D meshes, cameras,
  materials, lighting, offscreen rendering, export, resource
  lifecycle, profiling.
- **OpenGL, Vulkan, WebGPU: planned, not built.** They are reported
  as unavailable (`Graphics.backend_available` returns `false`) and
  are never advertised as working. See [`docs/backends.md`](docs/backends.md).

## Quick start

```sh
make            # build bin/por-pgx
./bin/por-pgx run examples/vector.pooria
```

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

## Modules

| Module | Purpose |
|---|---|
| `Graphics` | Backend discovery, version, lifecycle, stats |
| `Canvas` | 2D drawing: shapes, transforms, clip, blend, text, blits |
| `Image` | CPU RGBA buffers: edit, filter, crop/resize, load/save |
| `Texture` | Image-backed textures with filter and repeat |
| `Path` | Vector paths: line / quadratic / cubic, flatten, bounds |
| `Gradient` | Multi-stop colour ramps |
| `Font` | Dependency-free 5×7 stroke font |
| `Shader` | Built-in and expression pixel shaders |
| `Mesh` | Triangle soup: cube, quad, cylinder, transforms |
| `Camera3` | Perspective camera (view / projection / screen) |
| `Material` | Colour, diffuse/ambient, wireframe, cull flags |
| `Light` | Directional and point lights |
| `RenderTarget` | Depth-buffered offscreen 3D target |
| `Color`, `Vec2`, `Vec3`, `Rect`, `Mat4` | Pure POORIA math and colours |
| `Profiler` | Native counters and POORIA-side timings |

## Testing

```sh
make test       # C core + ASan/UBSan + POORIA test suite
make examples   # vector, image edit, data viz, shader, 3D
make bench      # software-backend timings
```

## Integration

POORIA Graphics is the shared foundation, not a third copy of the
game/UI drawing code: `pooria-game` keeps its raylib renderer and
`pooria-ui` keeps its retained-mode canvas, while both can use the
pure `Color`/`Vec*`/`Mat4`/`Gradient` modules and export offscreen
work through `Canvas`/`Image`. `pooria-xr` scene meshes and
`pooria-vision` image analysis can render and process headlessly
through `Mesh`, `RenderTarget` and `Image`.

## Layout

```
native/    VM-independent C11 core (pgx_*.c) + VM binding (pgx_native.c)
src/       POORIA modules (Color, Canvas, Image, Mesh, ...)
tests/     C core tests + POORIA tests
examples/  vector, image editing, data visualization, shaders, 3D
bench/     software-backend benchmarks
tools/     build.sh + patch_language.py (pinned pooria-language)
docs/      guide.md, backends.md
```

## License

MIT — see [LICENSE](LICENSE).
