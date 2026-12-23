# Canvas: a software render target you draw on, then inspect or export
# like an image. State: affine transform, intersected clip rect, blend
# mode, fill/stroke colours and line width — saved and restored with
# Canvas.save / Canvas.restore.
#
#   let cv be Canvas.make(320, 240).
#   Canvas.clear(cv, Color.NAVY).
#   Canvas.rect(cv, 10.0, 10.0, 40.0, 30.0, Color.RED).
#   Canvas.save_image(cv, "out.png").
#
# Canvas is also the 2D entry point for offscreen rendering: draw into
# a canvas, then Canvas.to_image, or RenderTarget for depth-buffered 3D.

use Color.
use Image.
use Texture.
use Path.
use Gradient.
use Font.

type Canvas {
  id as Int,
  width as Int,
  height as Int,
  depth as Bool
}

native pgx_canvas_make(width as Int, height as Int, depth as Bool) as Int.
native pgx_canvas_dispose(id as Int) as Void.
native pgx_canvas_to_image(id as Int) as Int.
native pgx_canvas_save_image(id as Int, path as Text) as Void.
native pgx_canvas_save(id as Int) as Void.
native pgx_canvas_restore(id as Int) as Void.
native pgx_canvas_set_transform(id as Int, a as Num, b as Num, c as Num, d as Num, e as Num, f as Num) as Void.
native pgx_canvas_identity(id as Int) as Void.
native pgx_canvas_translate(id as Int, x as Num, y as Num) as Void.
native pgx_canvas_scale(id as Int, sx as Num, sy as Num) as Void.
native pgx_canvas_rotate(id as Int, degrees as Num) as Void.
native pgx_canvas_set_fill(id as Int, color as Int) as Void.
native pgx_canvas_set_stroke(id as Int, color as Int) as Void.
native pgx_canvas_set_line_width(id as Int, width as Num) as Void.
native pgx_canvas_set_blend(id as Int, mode as Text) as Void.
native pgx_canvas_clip(id as Int, x as Num, y as Num, width as Num, height as Num) as Void.
native pgx_canvas_reset_clip(id as Int) as Void.
native pgx_canvas_clear(id as Int, color as Int) as Void.
native pgx_canvas_point(id as Int, x as Num, y as Num, color as Int) as Void.
native pgx_canvas_line(id as Int, x1 as Num, y1 as Num, x2 as Num, y2 as Num, color as Int, width as Num) as Void.
native pgx_canvas_rect(id as Int, x as Num, y as Num, width as Num, height as Num, color as Int) as Void.
native pgx_canvas_rect_outline(id as Int, x as Num, y as Num, width as Num, height as Num, color as Int, width as Num) as Void.
native pgx_canvas_rect_round(id as Int, x as Num, y as Num, width as Num, height as Num, radius as Num, color as Int) as Void.
native pgx_canvas_rect_round_outline(id as Int, x as Num, y as Num, width as Num, height as Num, radius as Num, color as Int, width as Num) as Void.
native pgx_canvas_ellipse(id as Int, cx as Num, cy as Num, rx as Num, ry as Num, color as Int) as Void.
native pgx_canvas_ellipse_outline(id as Int, cx as Num, cy as Num, rx as Num, ry as Num, color as Int, width as Num) as Void.
native pgx_canvas_circle(id as Int, cx as Num, cy as Num, radius as Num, color as Int) as Void.
native pgx_canvas_circle_outline(id as Int, cx as Num, cy as Num, radius as Num, color as Int, width as Num) as Void.
native pgx_canvas_triangle(id as Int, x1 as Num, y1 as Num, x2 as Num, y2 as Num, x3 as Num, y3 as Num, color as Int) as Void.
native pgx_canvas_polygon(id as Int, points as List[Num], color as Int) as Void.
native pgx_canvas_polyline(id as Int, points as List[Num], color as Int, width as Num, close as Bool) as Void.
native pgx_canvas_gradient_rect(id as Int, x as Num, y as Num, width as Num, height as Num, gx1 as Num, gy1 as Num, gx2 as Num, gy2 as Num, stops as List[Num], colors as List[Int]) as Void.
native pgx_canvas_draw_image(id as Int, image as Int, dx as Num, dy as Num, dw as Num, dh as Num, sx as Num, sy as Num, sw as Num, sh as Num, filter as Text, repeat as Bool, tint as Int) as Void.
native pgx_canvas_draw_texture(id as Int, texture as Int, dx as Num, dy as Num, dw as Num, dh as Num, sx as Num, sy as Num, sw as Num, sh as Num, tint as Int) as Void.
native pgx_canvas_pixel(id as Int, x as Int, y as Int) as Int.
native pgx_canvas_text(id as Int, text as Text, x as Num, y as Num, size as Num, color as Int, align as Int, line_width as Num) as Void.

function wrap(id as Int, width as Int, height as Int, depth as Bool) as Canvas
  return Canvas { id: id, width: width, height: height, depth: depth }.
end

function make(width as Int, height as Int) as Canvas
  return wrap(pgx_canvas_make(width, height, false), width, height, false).
end

function make_depth(width as Int, height as Int) as Canvas
  return wrap(pgx_canvas_make(width, height, true), width, height, true).
end

function dispose(canvas as Canvas) as Void
  pgx_canvas_dispose(canvas.id).
end

function to_image(canvas as Canvas) as Image
  return Image.wrap(pgx_canvas_to_image(canvas.id), canvas.width, canvas.height).
end

function save_image(canvas as Canvas, path as Text) as Void
  pgx_canvas_save_image(canvas.id, path).
end

function save(canvas as Canvas) as Void
  pgx_canvas_save(canvas.id).
end

function restore(canvas as Canvas) as Void
  pgx_canvas_restore(canvas.id).
end

function identity(canvas as Canvas) as Void
  pgx_canvas_identity(canvas.id).
end

function set_transform(canvas as Canvas, a as Num, b as Num, c as Num, d as Num, e as Num, f as Num) as Void
  pgx_canvas_set_transform(canvas.id, a, b, c, d, e, f).
end

function translate(canvas as Canvas, x as Num, y as Num) as Void
  pgx_canvas_translate(canvas.id, x, y).
end

function scale(canvas as Canvas, sx as Num, sy as Num) as Void
  pgx_canvas_scale(canvas.id, sx, sy).
end

# Clockwise degrees (y-down).
function rotate(canvas as Canvas, degrees as Num) as Void
  pgx_canvas_rotate(canvas.id, degrees).
end

function set_fill(canvas as Canvas, color as Int) as Void
  pgx_canvas_set_fill(canvas.id, color).
end

function set_stroke(canvas as Canvas, color as Int) as Void
  pgx_canvas_set_stroke(canvas.id, color).
end

function set_line_width(canvas as Canvas, width as Num) as Void
  pgx_canvas_set_line_width(canvas.id, width).
end

# mode: "over" (default), "replace", "add", "multiply", "screen".
function set_blend(canvas as Canvas, mode as Text) as Void
  pgx_canvas_set_blend(canvas.id, mode).
end

function clip(canvas as Canvas, x as Num, y as Num, width as Num, height as Num) as Void
  pgx_canvas_clip(canvas.id, x, y, width, height).
end

function reset_clip(canvas as Canvas) as Void
  pgx_canvas_reset_clip(canvas.id).
end

function clear(canvas as Canvas, color as Int) as Void
  pgx_canvas_clear(canvas.id, color).
end

function point(canvas as Canvas, x as Num, y as Num, color as Int) as Void
  pgx_canvas_point(canvas.id, x, y, color).
end

function line(canvas as Canvas, x1 as Num, y1 as Num, x2 as Num, y2 as Num, color as Int, width as Num) as Void
  pgx_canvas_line(canvas.id, x1, y1, x2, y2, color, width).
end

function rect(canvas as Canvas, x as Num, y as Num, width as Num, height as Num, color as Int) as Void
  pgx_canvas_rect(canvas.id, x, y, width, height, color).
end

function rect_outline(canvas as Canvas, x as Num, y as Num, width as Num, height as Num, color as Int, width as Num) as Void
  pgx_canvas_rect_outline(canvas.id, x, y, width, height, color, width).
end

function rect_round(canvas as Canvas, x as Num, y as Num, width as Num, height as Num, radius as Num, color as Int) as Void
  pgx_canvas_rect_round(canvas.id, x, y, width, height, radius, color).
end

function rect_round_outline(canvas as Canvas, x as Num, y as Num, width as Num, height as Num, radius as Num, color as Int, width as Num) as Void
  pgx_canvas_rect_round_outline(canvas.id, x, y, width, height, radius, color, width).
end

function ellipse(canvas as Canvas, cx as Num, cy as Num, rx as Num, ry as Num, color as Int) as Void
  pgx_canvas_ellipse(canvas.id, cx, cy, rx, ry, color).
end

function ellipse_outline(canvas as Canvas, cx as Num, cy as Num, rx as Num, ry as Num, color as Int, width as Num) as Void
  pgx_canvas_ellipse_outline(canvas.id, cx, cy, rx, ry, color, width).
end

function circle(canvas as Canvas, cx as Num, cy as Num, radius as Num, color as Int) as Void
  pgx_canvas_circle(canvas.id, cx, cy, radius, color).
end

function circle_outline(canvas as Canvas, cx as Num, cy as Num, radius as Num, color as Int, width as Num) as Void
  pgx_canvas_circle_outline(canvas.id, cx, cy, radius, color, width).
end

function triangle(canvas as Canvas, x1 as Num, y1 as Num, x2 as Num, y2 as Num, x3 as Num, y3 as Num, color as Int) as Void
  pgx_canvas_triangle(canvas.id, x1, y1, x2, y2, x3, y3, color).
end

# points: flat List[Num] [x0, y0, x1, y1, ...].
function polygon(canvas as Canvas, points as List[Num], color as Int) as Void
  pgx_canvas_polygon(canvas.id, points, color).
end

function polyline(canvas as Canvas, points as List[Num], color as Int, width as Num, close as Bool) as Void
  pgx_canvas_polyline(canvas.id, points, color, width, close).
end

function draw_path(canvas as Canvas, path as Path, steps as Int, color as Int) as Void
  pgx_canvas_polygon(canvas.id, Path.flatten(path, steps), color).
end

function stroke_path(canvas as Canvas, path as Path, steps as Int, color as Int, width as Num) as Void
  pgx_canvas_polyline(canvas.id, Path.flatten(path, steps), color, width, path.closed).
end

# Linear gradient fill of a rect, sampled along (gx1, gy1) -> (gx2, gy2)
# in user space.
function gradient_rect(canvas as Canvas, x as Num, y as Num, width as Num, height as Num, gx1 as Num, gy1 as Num, gx2 as Num, gy2 as Num, gradient as Gradient) as Void
  pgx_canvas_gradient_rect(canvas.id, x, y, width, height, gx1, gy1, gx2, gy2, gradient.positions, gradient.colors).
end

# filter: "nearest" or "bilinear". tint multiplies the source colour.
function draw_image(canvas as Canvas, image as Image, dx as Num, dy as Num, dw as Num, dh as Num, sx as Num, sy as Num, sw as Num, sh as Num, filter as Text, repeat as Bool, tint as Int) as Void
  pgx_canvas_draw_image(canvas.id, image.id, dx, dy, dw, dh, sx, sy, sw, sh, filter, repeat, tint).
end

function draw_image_full(canvas as Canvas, image as Image, dx as Num, dy as Num, dw as Num, dh as Num, filter as Text) as Void
  pgx_canvas_draw_image(canvas.id, image.id, dx, dy, dw, dh, 0.0, 0.0, to_num(image.width), to_num(image.height), filter, false, 0xFFFFFFFF).
end

function draw_texture(canvas as Canvas, texture as Texture, dx as Num, dy as Num, dw as Num, dh as Num, sx as Num, sy as Num, sw as Num, sh as Num, tint as Int) as Void
  pgx_canvas_draw_texture(canvas.id, texture.id, dx, dy, dw, dh, sx, sy, sw, sh, tint).
end

function draw_texture_full(canvas as Canvas, texture as Texture, dx as Num, dy as Num, dw as Num, dh as Num, tint as Int) as Void
  pgx_canvas_draw_texture(canvas.id, texture.id, dx, dy, dw, dh, 0.0, 0.0, to_num(texture.width), to_num(texture.height), tint).
end

function pixel(canvas as Canvas, x as Int, y as Int) as Int
  return pgx_canvas_pixel(canvas.id, x, y).
end

# align: 0 left (x is the left edge), 1 center (x is the centre),
# 2 right (x is the right edge). y is the top of the glyphs.
function text(canvas as Canvas, text as Text, x as Num, y as Num, size as Num, color as Int, align as Int) as Void
  pgx_canvas_text(canvas.id, text, x, y, size, color, align, 0.0).
end

function text_left(canvas as Canvas, text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  pgx_canvas_text(canvas.id, text, x, y, size, color, 0, 0.0).
end

function text_center(canvas as Canvas, text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  pgx_canvas_text(canvas.id, text, x, y, size, color, 1, 0.0).
end

function text_right(canvas as Canvas, text as Text, x as Num, y as Num, size as Num, color as Int) as Void
  pgx_canvas_text(canvas.id, text, x, y, size, color, 2, 0.0).
end

# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
