# Graphics: the POORIA Graphics umbrella. Use this module for
# backend discovery and lifecycle; the drawing work lives in Canvas,
# Image, Texture, Shader, RenderTarget and the pure math modules.
#
#   Graphics.version()            # "0.1.0"
#   Graphics.backends()            # ["software"]
#   Graphics.backend_available("opengl")   # false (planned, not built)
#   Graphics.dispose_all()

native pgx_version() as Text.
native pgx_backends() as List[Text].
native pgx_backend_available(name as Text) as Bool.
native pgx_backend_capabilities(name as Text) as Map[Text, Int].
native pgx_stats() as Map[Text, Int].
native pgx_reset_stats() as Void.
native pgx_dispose_all() as Void.

function version() as Text
  return pgx_version().
end

function backends() as List[Text]
  return pgx_backends().
end

# True only for backends that are implemented and tested. Asking for a
# planned backend ("opengl", "vulkan", "webgpu") returns false here
# and raises in backend_capabilities — never a silent fallback.
function backend_available(name as Text) as Bool
  return pgx_backend_available(name).
end

# Capability map for an implemented backend: keys 2d, 3d, shaders,
# offscreen, image_io, depth (1 = supported, 0 = not).
function backend_capabilities(name as Text) as Map[Text, Int]
  return pgx_backend_capabilities(name).
end

function stats() as Map[Text, Int]
  return pgx_stats().
end

function reset_stats() as Void
  pgx_reset_stats().
end

function dispose_all() as Void
  pgx_dispose_all().
end
