# 3D rendering: a lit, rotating cube on a depth-buffered target.
use Mesh.
use Camera3.
use Material.
use Light.
use RenderTarget.
use Vec3.
use Color.

let target be RenderTarget.make(480, 360).
RenderTarget.clear(target, Color.rgb(10, 12, 20)).

let cube be Mesh.cube(1.6).
let cam be Camera3.at(Vec3.make(2.2, 1.4, 3.4), Vec3.make(0.0, 0.0, 0.0)).
let key be Light.directional(0xFFFFFFFF, 1.0, Vec3.make(0.3, 0.8, 0.6)).
let fill be Light.point(0xFFB347FF, 0.6, Vec3.make(-2.0, -1.0, 2.0)).
let mat be Material.shaded(Color.rgb(90, 140, 230)).

RenderTarget.render(target, cube, cam, mat, [key, fill]).
RenderTarget.save_image(target, "examples/render_3d.png").
print("wrote examples/render_3d.png").
