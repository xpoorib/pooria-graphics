# Native graphics tests: the software backend via the POORIA API.
# Run with `por-pgx test` (or `por-pgx run tests/graphics_test.por`).
use Color.
use Canvas.
use Image.
use Texture.
use Shader.
use Font.
use Graphics.
use Strings.
use Profiler.
use Mesh.
use Camera3.
use Material.
use Light.
use RenderTarget.
use Path.
use Gradient.
use Math.
use Vec3.
use Vec2.
use Mat4.
use Collections.

function Strings_contains(text as Text, needle as Text) as Bool
  return Strings.contains(text, needle).
end

function Math_abs(value as Num) as Num
  if value < 0.0 then
    return -value.
  end
  return value.
end

function near(a as Num, b as Num) as Bool
  return Math_abs(a - b) < 0.000001.
end

# --- Backend discovery -------------------------------------------------
assert(Graphics.version() == "0.1.0", "version").
assert(len(Graphics.backends()) == 1 and Graphics.backends()[0] == "software", "only the software backend is built").
assert(Graphics.backend_available("software"), "software is available").
assert(not Graphics.backend_available("opengl"), "opengl is not built").
assert(not Graphics.backend_available("vulkan"), "vulkan is not built").
assert(not Graphics.backend_available("webgpu"), "webgpu is not built").
let caps be Graphics.backend_capabilities("software").
assert(caps["2d"] == 1, "software supports 2d").
assert(caps["3d"] == 1, "software supports 3d").
assert(caps["shaders"] == 1, "software supports shaders").
assert(caps["offscreen"] == 1, "software supports offscreen").
assert(caps["image_io"] == 1, "software supports image io").
assert(caps["depth"] == 1, "software supports depth").
attempt
  Graphics.backend_capabilities("opengl").
  raise "unreachable".
rescue e as Error
  assert(e.kind == "value" and Strings_contains(e.message, "opengl"), "unknown backend raises").
end

# --- Canvas 2D ----------------------------------------------------------
let cv be Canvas.make(32, 24).
Canvas.clear(cv, Color.NAVY).
assert(Canvas.pixel(cv, 0, 0) == Color.NAVY, "clear fills").
Canvas.rect(cv, 4.0, 4.0, 8.0, 6.0, Color.RED).
assert(Canvas.pixel(cv, 5, 5) == Color.RED, "rect fills").
assert(Canvas.pixel(cv, 12, 4) != Color.RED, "rect is half-open").
Canvas.circle(cv, 20.0, 12.0, 4.0, Color.GREEN).
assert(Canvas.pixel(cv, 20, 12) == Color.GREEN, "circle centre").
Canvas.line(cv, 0.0, 23.5, 31.0, 23.5, Color.WHITE, 1.0).
assert(Canvas.pixel(cv, 16, 23) == Color.WHITE, "line draws").
Canvas.clip(cv, 2.0, 2.0, 8.0, 8.0).
Canvas.rect(cv, 0.0, 0.0, 32.0, 24.0, Color.YELLOW).
assert(Canvas.pixel(cv, 1, 1) != Color.YELLOW, "clip blocks outside").
assert(Canvas.pixel(cv, 4, 4) == Color.YELLOW, "clip allows inside").
Canvas.reset_clip(cv).
Canvas.save(cv).
Canvas.translate(cv, 8.0, 0.0).
Canvas.rect(cv, 0.0, 0.0, 2.0, 2.0, Color.CYAN).
Canvas.restore(cv).
assert(Canvas.pixel(cv, 8, 0) == Color.CYAN, "transform applies after save").
assert(Canvas.pixel(cv, 0, 0) != Color.CYAN, "restore resets transform").
Canvas.rect_round(cv, 10.0, 10.0, 10.0, 10.0, 3.0, Color.MAGENTA).
assert(Canvas.pixel(cv, 15, 15) == Color.MAGENTA, "rounded rect fills").
Canvas.ellipse(cv, 26.0, 20.0, 4.0, 2.0, Color.ORANGE).
assert(Canvas.pixel(cv, 26, 20) == Color.ORANGE, "ellipse fills").

# Gradient fill.
let grad be Gradient.two(Color.BLACK, Color.WHITE).
Canvas.gradient_rect(cv, 0.0, 0.0, 16.0, 2.0, 0.0, 0.0, 16.0, 0.0, grad).
assert(Canvas.pixel(cv, 0, 0) == 0x080808FF, "gradient start is near black").
assert(Canvas.pixel(cv, 15, 0) == 0xF7F7F7FF, "gradient end is near white").

# --- Text ---------------------------------------------------------------
assert(Font.has(65), "font has A").
assert(not Font.has(0), "font has no NUL").
assert(Font.text_width("AAAA", 7.0) == 24.0, "text width is 6 units per glyph at size 7").
Canvas.text_left(cv, "Hi", 2.0, 2.0, 12.0, Color.WHITE).
assert(Canvas.pixel(cv, 2, 2) == Color.WHITE, "text strokes pixels").
let img be Canvas.to_image(cv).
assert(img.width == 32 and img.height == 24, "to_image keeps size").
assert(Image.pixel(img, 20, 12) == Color.GREEN, "to_image copies pixels").

# --- Image operations ---------------------------------------------------
let pic be Image.make(4, 4, Color.WHITE).
Image.set_pixel(pic, 1, 1, Color.BLACK).
assert(Image.pixel(pic, 1, 1) == Color.BLACK, "set_pixel").
Image.invert(pic).
assert(Image.pixel(pic, 0, 0) == 0x000000FF, "invert white").
assert(Image.pixel(pic, 1, 1) == Color.WHITE, "invert black").
Image.fill(pic, Color.RED).
assert(Image.pixel(pic, 3, 3) == Color.RED, "fill").
Image.grayscale(pic).
assert(Image.pixel(pic, 0, 0) == 0x636363FF, "grayscale uses luma weights").
Image.flip_h(pic).
assert(Image.pixel(pic, 0, 0) == 0x636363FF, "flip_h keeps uniform image").
let small be Image.resize(pic, 2, 2, "nearest").
assert(small.width == 2 and small.height == 2, "resize dimensions").
let part be Image.crop(pic, 1, 1, 2, 2).
assert(part.width == 2, "crop dimensions").
assert(Image.pixel(part, 0, 0) == 0x636363FF, "crop content").
Image.blur(pic, 1).
let hist be Image.histogram(pic).
assert(len(hist) == 256, "histogram has 256 bins").

# --- Texture ------------------------------------------------------------
let tex be Texture.from_image(pic).
assert(tex.width == 4 and tex.height == 4, "texture dimensions").
Texture.set_filter(tex, "bilinear").
Texture.set_repeat(tex, true).
let tcv be Canvas.make(8, 8).
Canvas.clear(tcv, Color.BLACK).
Canvas.draw_texture_full(tcv, tex, 0.0, 0.0, 8.0, 8.0, 0xFFFFFFFF).
assert(Canvas.pixel(tcv, 0, 0) != Color.BLACK, "texture draws").

# --- Shaders ------------------------------------------------------------
assert(Shader.is_builtin("invert"), "invert is builtin").
assert(not Shader.is_builtin("nope"), "unknown shader is not builtin").
let inv be Shader.compile("invert").
Shader.apply_image(pic, inv, 0.0).
let wave be Shader.compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 6.2831 + time)), color.a)").
assert(wave.id > 0, "shader compiles").
Shader.set_uniform(wave, "u_gain", 1.0).
Shader.apply_image(pic, wave, 0.0).
Canvas.save_image(tcv, "tests/graphics_tmp.ppm").
let loaded be Image.load("tests/graphics_tmp.ppm").
assert(loaded.width == 8 and loaded.height == 8, "PPM roundtrip size").
assert(Image.pixel(loaded, 0, 0) == Canvas.pixel(tcv, 0, 0), "PPM roundtrip pixels").
attempt
  Image.load("tests/graphics_tmp.png").
  raise "unreachable".
rescue e as Error
  assert(e.kind == "io", "PNG decoding raises an io error").
end

# --- 3D -----------------------------------------------------------------
let target be RenderTarget.make(32, 32).
RenderTarget.clear(target, Color.BLACK).
let cube be Mesh.cube(1.0).
let cam be Camera3.at(Vec3.make(0.0, 0.0, 3.0), Vec3.make(0.0, 0.0, 0.0)).
let key be Light.directional(0xFFFFFFFF, 1.0, Vec3.make(0.0, 0.0, 1.0)).
let mat be Material.unlit(Color.ORANGE).
RenderTarget.render(target, cube, cam, mat, [key]).
assert(RenderTarget.pixel(target, 16, 16) == Color.ORANGE, "cube front face renders unlit").
let wire_cube be Material.wireframe(Color.WHITE).
RenderTarget.clear(target, Color.BLACK).
RenderTarget.render(target, cube, cam, wire_cube, [key]).
assert(RenderTarget.pixel(target, 2, 16) == Color.BLACK, "wireframe leaves outside clear").
assert(RenderTarget.pixel(target, 11, 16) == Color.WHITE, "wireframe draws the face edge").

# --- Profiler -----------------------------------------------------------
Profiler.reset().
assert(Profiler.snapshot()["draws"] >= 0, "stats snapshot").
let timed be Profiler.measure("draw", function() as Int
  let c be Canvas.make(4, 4).
  Canvas.clear(c, Color.RED).
  return 42.
end).
assert(timed == 42, "measure returns the fn result").
assert(Profiler.last("draw") >= 0.0, "measure records timing").
assert(Profiler.last("never") == 0.0, "unknown timing reads 0").

# --- Stale handles ------------------------------------------------------
let ghost be Image.make(2, 2, Color.WHITE).
Image.dispose(ghost).
attempt
  Image.pixel(ghost, 0, 0).
  raise "unreachable".
rescue e as Error
  assert(e.kind == "handle", "stale handle raises").
end

print("graphics ok").
