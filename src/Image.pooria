# Image: a CPU RGBA buffer (software backend). The handle is a
# generation-checked Int; disposing it invalidates the handle.
# Formats: load/save PPM (P6/P3) and BMP (24/32-bit); PNG export is
# supported (stored DEFLATE), PNG decoding is not (explicit error).
#
#   let img be Image.make(64, 64, Color.NAVY).
#   Image.set_pixel(img, 1, 2, Color.RED).
#   Image.save(img, "out.png").

use Color.

type Image {
  id as Int,
  width as Int,
  height as Int
}

native pgx_image_make(width as Int, height as Int, fill as Int) as Int.
native pgx_image_from_pixels(width as Int, height as Int, pixels as List[Int]) as Int.
native pgx_image_pixels(id as Int) as List[Int].
native pgx_image_pixel(id as Int, x as Int, y as Int) as Int.
native pgx_image_set_pixel(id as Int, x as Int, y as Int, color as Int) as Void.
native pgx_image_fill(id as Int, color as Int) as Void.
native pgx_image_invert(id as Int) as Void.
native pgx_image_grayscale(id as Int) as Void.
native pgx_image_threshold(id as Int, level as Int) as Void.
native pgx_image_flip_h(id as Int) as Void.
native pgx_image_flip_v(id as Int) as Void.
native pgx_image_blur(id as Int, radius as Int) as Void.
native pgx_image_blend(destination as Int, source as Int, alpha as Num) as Void.
native pgx_image_crop(id as Int, x as Int, y as Int, width as Int, height as Int) as Int.
native pgx_image_resize(id as Int, width as Int, height as Int, filter as Text) as Int.
native pgx_image_load(path as Text) as List[Int].
native pgx_image_save(id as Int, path as Text) as Void.
native pgx_image_dispose(id as Int) as Void.
native pgx_image_histogram(id as Int) as List[Int].

function wrap(id as Int, width as Int, height as Int) as Image
  return Image { id: id, width: width, height: height }.
end

function make(width as Int, height as Int, fill as Int) as Image
  return wrap(pgx_image_make(width, height, fill), width, height).
end

function from_pixels(width as Int, height as Int, pixels as List[Int]) as Image
  return wrap(pgx_image_from_pixels(width, height, pixels), width, height).
end

function load(path as Text) as Image
  let info be pgx_image_load(path).
  return wrap(info[0], info[1], info[2]).
end

function pixels(image as Image) as List[Int]
  return pgx_image_pixels(image.id).
end

function pixel(image as Image, x as Int, y as Int) as Int
  return pgx_image_pixel(image.id, x, y).
end

function set_pixel(image as Image, x as Int, y as Int, color as Int) as Void
  pgx_image_set_pixel(image.id, x, y, color).
end

function fill(image as Image, color as Int) as Void
  pgx_image_fill(image.id, color).
end

function invert(image as Image) as Void
  pgx_image_invert(image.id).
end

function grayscale(image as Image) as Void
  pgx_image_grayscale(image.id).
end

function threshold(image as Image, level as Int) as Void
  pgx_image_threshold(image.id, level).
end

function flip_h(image as Image) as Void
  pgx_image_flip_h(image.id).
end

function flip_v(image as Image) as Void
  pgx_image_flip_v(image.id).
end

function blur(image as Image, radius as Int) as Void
  pgx_image_blur(image.id, radius).
end

function blend(destination as Image, source as Image, alpha as Num) as Void
  pgx_image_blend(destination.id, source.id, alpha).
end

function crop(image as Image, x as Int, y as Int, width as Int, height as Int) as Image
  return wrap(pgx_image_crop(image.id, x, y, width, height), width, height).
end

function resize(image as Image, width as Int, height as Int, filter as Text) as Image
  return wrap(pgx_image_resize(image.id, width, height, filter), width, height).
end

function save(image as Image, path as Text) as Void
  pgx_image_save(image.id, path).
end

function histogram(image as Image) as List[Int]
  return pgx_image_histogram(image.id).
end

function dispose(image as Image) as Void
  pgx_image_dispose(image.id).
end
