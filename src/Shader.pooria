# Shader: software pixel shaders. A shader is a built-in effect or a
# compiled expression over uv / color / time / iResolution / u_*
# uniforms, evaluated per pixel on the CPU.
#
#   let wave be Shader.compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 6.2831 + time)), color.a)").
#   Shader.apply_image(img, wave, 1.25).
#
# Built-ins: identity, invert, grayscale, sepia, threshold.

use Image.
use Canvas.

type Shader {
  id as Int
}

native pgx_shader_compile(source as Text) as Int.
native pgx_shader_is_builtin(name as Text) as Bool.
native pgx_shader_dispose(id as Int) as Void.
native pgx_shader_set_uniform(id as Int, name as Text, value as Num) as Void.
native pgx_shader_apply_image(id as Int, image as Int, time as Num) as Void.
native pgx_shader_apply_canvas(id as Int, canvas as Int, time as Num) as Void.

function wrap(id as Int) as Shader
  return Shader { id: id }.
end

function compile(source as Text) as Shader
  return wrap(pgx_shader_compile(source)).
end

function is_builtin(name as Text) as Bool
  return pgx_shader_is_builtin(name).
end

function set_uniform(shader as Shader, name as Text, value as Num) as Void
  pgx_shader_set_uniform(shader.id, name, value).
end

function apply_image(image as Image, shader as Shader, time as Num) as Void
  pgx_shader_apply_image(shader.id, image.id, time).
end

function apply_canvas(canvas as Canvas, shader as Shader, time as Num) as Void
  pgx_shader_apply_canvas(shader.id, canvas.id, time).
end

function dispose(shader as Shader) as Void
  pgx_shader_dispose(shader.id).
end
