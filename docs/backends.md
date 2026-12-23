# Rendering backends

| Backend | Status | Notes |
|---|---|---|
| Software | **Implemented and tested** | C11 + libm only. 2D canvas, images, vector font, expression shaders, 3D rasterizer with depth, PPM/BMP/PNG export. |
| OpenGL | Planned | Not built, not advertised. Will reuse the `pgx_*` core API behind the same POORIA surface. |
| Vulkan | Planned | Not built, not advertised. |
| WebGPU | Planned | Not built, not advertised. |

A backend becomes "supported" only when:

1. it is registered in `native/pgx_core.c` (`pgx_backend_register`),
2. its capability bits are set from measured behaviour,
3. the `tests/` pixel-level assertions pass against it, and
4. `Graphics.backend_available` returns `true` for it.

Until then, asking for a planned backend returns `false` from
`backend_available` and raises from `backend_capabilities` — never a
silent fallback to software. The software backend is the reference
implementation: its pixel output defines the expected behaviour for
the other backends.
