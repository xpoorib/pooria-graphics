# Pure math modules: Vec2, Vec3, Rect, Mat4, Path, Gradient, Mesh, Camera3.
use Math.
use Vec2.
use Vec3.
use Rect.
use Mat4.
use Path.
use Gradient.
use Color.
use Mesh.
use Camera3.
use Collections.

function near(a as Num, b as Num) as Bool
  return Math.abs(a - b) < 0.000001.
end

let v be Vec2.make(3.0, 4.0).
assert(Vec2.length(v) == 5.0, "Vec2 length").
assert(near(Vec2.normalized(v).x, 0.6), "Vec2 normalized").
assert(Vec2.dot(v, Vec2.make(1.0, 2.0)) == 11.0, "Vec2 dot").
assert(near(Vec2.rotate(Vec2.make(1.0, 0.0), 90.0).y, 1.0), "Vec2 rotate clockwise").
assert(near(Vec2.distance(Vec2.make(0.0, 0.0), Vec2.make(3.0, 4.0)), 5.0), "Vec2 distance").

let w be Vec3.make(1.0, 0.0, 0.0).
let u be Vec3.make(0.0, 1.0, 0.0).
assert(Vec3.cross(w, u).z == 1.0, "Vec3 cross x*y=z").
assert(Vec3.dot(w, u) == 0.0, "Vec3 dot orthogonal").
assert(near(Vec3.length(Vec3.make(2.0, 3.0, 6.0)), 7.0), "Vec3 length").

let rect be Rect.make(10.0, 20.0, 30.0, 40.0).
assert(Rect.contains(rect, 39.0, 59.0), "Rect contains interior").
assert(not Rect.contains(rect, 40.0, 20.0), "Rect excludes right edge").
let inter be Rect.intersection(rect, Rect.make(30.0, 50.0, 30.0, 30.0)).
assert(inter.x == 30.0 and inter.y == 50.0 and inter.width == 10.0 and inter.height == 10.0, "Rect intersection").
assert(Rect.overlaps(rect, Rect.make(39.0, 59.0, 2.0, 2.0)), "Rect overlaps").
assert(Rect.grow(Rect.make(0.0, 0.0, 10.0, 10.0), 5.0).width == 20.0, "Rect grow").

assert(Mat4.is_identity(Mat4.identity()), "Mat4 identity").
let t be Mat4.translate(10.0, 20.0, 30.0).
let p be Mat4.transform_point(t, Vec3.make(1.0, 2.0, 3.0)).
assert(p.x == 11.0 and p.y == 22.0 and p.z == 33.0, "Mat4 translate point").
let back be Mat4.transform_point(Mat4.invert(t), p).
assert(back.x == 1.0 and back.y == 2.0 and back.z == 3.0, "Mat4 invert roundtrip").
let rot be Mat4.transform_point(Mat4.rotate_z(90.0), Vec3.make(1.0, 0.0, 0.0)).
assert(near(rot.x, 0.0) and near(rot.y, 1.0), "Mat4 rotate_z").
let sc be Mat4.transform_point(Mat4.scale(2.0, 3.0, 4.0), Vec3.make(1.0, 1.0, 1.0)).
assert(sc.x == 2.0 and sc.y == 3.0 and sc.z == 4.0, "Mat4 scale").
let proj be Mat4.perspective(90.0, 1.0, 1.0, 10.0).
let ndc be Mat4.transform_point(proj, Vec3.make(0.0, 0.0, -1.0)).
assert(near(ndc.z, -1.0), "perspective near plane maps to -1").
let far_ndc be Mat4.transform_point(proj, Vec3.make(0.0, 0.0, -10.0)).
assert(near(far_ndc.z, 1.0), "perspective far plane maps to 1").

let path be Path.make().
Path.move_to(path, 0.0, 0.0).
Path.line_to(path, 10.0, 0.0).
Path.line_to(path, 10.0, 10.0).
Path.close(path).
let pts be Path.flatten(path, 4).
assert(len(pts) == 8, "Path line flatten has 4 points").
assert(pts[0] == 0.0 and pts[1] == 0.0 and pts[2] == 10.0 and pts[3] == 0.0, "Path flatten order").
assert(pts[6] == 0.0 and pts[7] == 0.0, "Path close returns to start").
let curve be Path.make().
Path.move_to(curve, 0.0, 0.0).
Path.quad_to(curve, 50.0, 50.0, 100.0, 0.0).
let flat be Path.flatten(curve, 2).
assert(len(flat) == 6, "quad flatten samples").
assert(near(flat[2], 50.0) and near(flat[3], 25.0), "quadratic midpoint is (50, 25)").
let bounds be Path.bounds(curve, 8).
assert(bounds[0] == 0.0 and bounds[2] == 100.0, "Path bounds x").

let grad be Gradient.two(Color.BLACK, Color.WHITE).
assert(Gradient.color_at(grad, 0.0) == Color.BLACK, "gradient at 0").
assert(Gradient.color_at(grad, 1.0) == Color.WHITE, "gradient at 1").
assert(Gradient.color_at(grad, 0.5) == 0x7F7F7FFF, "gradient midpoint").
let tri_grad be Gradient.make([0.0, 0.5, 1.0], [Color.BLACK, Color.RED, Color.WHITE]).
assert(Gradient.color_at(tri_grad, 0.25) == Color.mix(Color.BLACK, Color.RED, 0.5), "gradient segment interpolation").

let cube be Mesh.cube(2.0).
assert(Mesh.vertex_count(cube) == 24, "cube has 24 vertices").
assert(Mesh.triangle_count(cube) == 12, "cube has 12 triangles").
let cyl be Mesh.cylinder(1.0, 2.0, 8).
assert(Mesh.triangle_count(cyl) == 16, "cylinder 8 segments has 16 triangles").
let moved_cube be Mesh.moved(Mesh.cube(1.0), 5.0, 0.0, 0.0).
assert(moved_cube.positions[0] - 5.0 > -0.51 and moved_cube.positions[0] - 5.0 < -0.49, "Mesh moved shifts x").

let cam be Camera3.at(Vec3.make(0.0, 0.0, 5.0), Vec3.make(0.0, 0.0, 0.0)).
let origin_screen be Camera3.to_screen(cam, Vec3.make(0.0, 0.0, 0.0), 100.0, 100.0).
assert(near(origin_screen.x, 50.0) and near(origin_screen.y, 50.0), "camera target projects to centre").
let fwd be Camera3.to_screen(cam, Vec3.make(0.0, 0.0, 0.0), 100.0, 100.0).
assert(fwd.x == origin_screen.x and fwd.y == origin_screen.y, "camera projection is stable").
print("math ok").
