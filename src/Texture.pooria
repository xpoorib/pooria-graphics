# Texture: an image-backed texture for the software backend. A texture
# owns a copy of its pixels plus sampling settings (filter and repeat);
# Canvas.draw_texture reads them. On GPU backends this record becomes
# the handle for a GPU texture — the POORIA surface stays the same.

use Image.

type Texture {
  id as Int,
  width as Int,
  height as Int
}

native pgx_texture_from_image(image as Int) as Int.
native pgx_texture_load(path as Text) as List[Int].
native pgx_texture_set_filter(id as Int, filter as Text) as Void.
native pgx_texture_set_repeat(id as Int, repeat as Bool) as Void.
native pgx_texture_dispose(id as Int) as Void.

function wrap(id as Int, width as Int, height as Int) as Texture
  return Texture { id: id, width: width, height: height }.
end

function from_image(image as Image) as Texture
  return wrap(pgx_texture_from_image(image.id), image.width, image.height).
end

function load(path as Text) as Texture
  let info be pgx_texture_load(path).
  return wrap(info[0], info[1], info[2]).
end

# filter: "nearest" (default, sharp) or "bilinear" (smooth).
function set_filter(texture as Texture, filter as Text) as Void
  pgx_texture_set_filter(texture.id, filter).
end

function set_repeat(texture as Texture, repeat as Bool) as Void
  pgx_texture_set_repeat(texture.id, repeat).
end

function dispose(texture as Texture) as Void
  pgx_texture_dispose(texture.id).
end
