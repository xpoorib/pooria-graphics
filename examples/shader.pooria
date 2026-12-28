# Shader effects: compile a GLSL-flavoured expression and apply it
# frame by frame to a canvas, exporting one still per frame.
use Canvas.
use Color.
use Shader.
use Time.

let cv be Canvas.make(320, 180).
Canvas.clear(cv, Color.NAVY).
Canvas.circle(cv, 160.0, 90.0, 50.0, Color.WHITE).
Canvas.rect(cv, 20.0, 20.0, 60.0, 40.0, Color.RED).

let wave be Shader.compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 12.566 + time * 2.0 + uv.y * 6.283)), color.a)").
let hue_shift be Shader.compile("vec4(vec3(sin(uv.x * 3.14159 + time), cos(uv.y * 3.14159 + time), 0.5), 1.0)").

Shader.apply_canvas(cv, wave, 0.0).
Canvas.save_image(cv, "examples/shader_wave.png").
Shader.apply_canvas(cv, hue_shift, 1.0).
Canvas.save_image(cv, "examples/shader_hue.png").
print("wrote examples/shader_wave.png and examples/shader_hue.png").
