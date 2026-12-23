# RenderTarget: a depth-buffered offscreen canvas for 3D rendering.
# This is the software backend's render target: render meshes into it,
# then export it (save_image) or blit it with Canvas.draw_image.
# On GPU backends the same record becomes a framebuffer handle.
#
#   let target be RenderTarget.make(320, 240).
#   RenderTarget.render(target, cube, camera, material, lights).
#   RenderTarget.save_image(target, "cube.png").
#
# The user transform is ignored by 3D rendering (device space);
# call Canvas.identity first if you drew 2D into the same target.

use Canvas.
use Mesh.
use Camera3.
use Material.
use Light.
use Collections.

native pgx_render_mesh(canvas as Int, positions as List[Num], normals as List[Num], indices as List[Int], view as List[Num], projection as List[Num], color as Int, diffuse as Num, ambient as Num, wireframe as Bool, cull_backface as Bool, light_params as List[Num], light_colors as List[Int]) as Void.

# A Canvas with a depth buffer, exposed through its own record so the
# 3D helpers cannot be called with an unbuffered canvas by accident.
type RenderTarget {
  canvas as Canvas
}

function make(width as Int, height as Int) as RenderTarget
  return RenderTarget { canvas: Canvas.make_depth(width, height) }.
end

function canvas(target as RenderTarget) as Canvas
  return target.canvas.
end

function clear(target as RenderTarget, color as Int) as Void
  Canvas.clear(target.canvas, color).
end

function render(target as RenderTarget, mesh as Mesh, camera as Camera3, material as Material, lights as List[Light]) as Void
  let params as List[Num] be [].
  let colors as List[Int] be [].
  for light in lights do
    Collections.push(params, to_num(light.kind)).
    Collections.push(params, light.vector.x).
    Collections.push(params, light.vector.y).
    Collections.push(params, light.vector.z).
    Collections.push(params, light.intensity).
    Collections.push(colors, light.color).
  end
  pgx_render_mesh(target.canvas.id, mesh.positions, mesh.normals, mesh.indices,
    Camera3.view(camera), Camera3.projection(camera), material.color, material.diffuse, material.ambient,
    material.wireframe, material.cull_backface, params, colors).
end

function render_with(target as RenderTarget, mesh as Mesh, view as List[Num], projection as List[Num], material as Material, lights as List[Light]) as Void
  let params as List[Num] be [].
  let colors as List[Int] be [].
  for light in lights do
    Collections.push(params, to_num(light.kind)).
    Collections.push(params, light.vector.x).
    Collections.push(params, light.vector.y).
    Collections.push(params, light.vector.z).
    Collections.push(params, light.intensity).
    Collections.push(colors, light.color).
  end
  pgx_render_mesh(target.canvas.id, mesh.positions, mesh.normals, mesh.indices,
    view, projection, material.color, material.diffuse, material.ambient,
    material.wireframe, material.cull_backface, params, colors).
end

function pixel(target as RenderTarget, x as Int, y as Int) as Int
  return Canvas.pixel(target.canvas, x, y).
end

function save_image(target as RenderTarget, path as Text) as Void
  Canvas.save_image(target.canvas, path).
end

function dispose(target as RenderTarget) as Void
  Canvas.dispose(target.canvas).
end

# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
