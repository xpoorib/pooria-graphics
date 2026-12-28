# Software-backend benchmarks. Run: por-pgx run bench/bench.por
# Reports the POORIA-side timings recorded by Profiler.measure.
use Canvas.
use Color.
use Image.
use Shader.
use Profiler.
use Mesh.
use Camera3.
use Material.
use Light.
use RenderTarget.
use Vec3.

function to_num(value as Int) as Num
  return value.
end

Profiler.reset().

Profiler.measure("canvas clear 512x512", function() as Void
  let cv be Canvas.make(512, 512).
  Canvas.clear(cv, Color.NAVY).
end).

Profiler.measure("canvas 200 rects", function() as Void
  let cv be Canvas.make(512, 512).
  Canvas.clear(cv, Color.NAVY).
  for i from 0 to 199 do
    Canvas.rect(cv, to_num(i % 400), to_num((i * 7) % 400), 20.0, 20.0, Color.RED).
  end
end).

Profiler.measure("canvas 1000 lines", function() as Void
  let cv be Canvas.make(512, 512).
  Canvas.clear(cv, Color.BLACK).
  for i from 0 to 999 do
    Canvas.line(cv, to_num(i % 512), 0.0, to_num((i * 3) % 512), 511.0, Color.WHITE, 1.0).
  end
end).

Profiler.measure("image blur 256x256 r2", function() as Void
  let img be Image.make(256, 256, Color.WHITE).
  Image.blur(img, 2).
end).

Profiler.measure("shader wave 256x256", function() as Void
  let img be Image.make(256, 256, Color.WHITE).
  let wave be Shader.compile("vec4(color.rgb * (0.5 + 0.5 * sin(uv.x * 12.566 + time)), color.a)").
  Shader.apply_image(img, wave, 0.0).
end).

Profiler.measure("render cube 320x240", function() as Void
  let target be RenderTarget.make(320, 240).
  RenderTarget.clear(target, Color.BLACK).
  let cube be Mesh.cube(1.0).
  let cam be Camera3.at(Vec3.make(0.0, 0.0, 3.0), Vec3.make(0.0, 0.0, 0.0)).
  let key be Light.directional(0xFFFFFFFF, 1.0, Vec3.make(0.0, 0.0, 1.0)).
  RenderTarget.render(target, cube, cam, Material.shaded(Color.ORANGE), [key]).
end).

print("benchmarks (milliseconds):").
for name in ["canvas clear 512x512", "canvas 200 rects", "canvas 1000 lines", "image blur 256x256 r2", "shader wave 256x256", "render cube 320x240"] do
  print(name + ": " + to_text(Profiler.last(name))).
end
print(to_text(Profiler.snapshot())).
