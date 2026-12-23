# Camera3: a perspective camera. Right-handed world space; the camera
# looks down -z in its own frame. Pure POORIA.

use Vec3.
use Vec2.
use Mat4.

type Camera3 {
  position as Vec3,
  target as Vec3,
  up as Vec3,
  fov as Num,
  aspect as Num,
  near as Num,
  far as Num
}

function make(position as Vec3, target as Vec3, fov as Num, aspect as Num) as Camera3
  return Camera3 { position: position, target: target, up: Vec3.make(0.0, 1.0, 0.0), fov: fov, aspect: aspect, near: 0.1, far: 100.0 }.
end

function at(position as Vec3, target as Vec3) as Camera3
  return make(position, target, 60.0, 1.0).
end

function set_near_far(camera as Camera3, near as Num, far as Num) as Void
  set camera.near to near.
  set camera.far to far.
end

function set_aspect(camera as Camera3, aspect as Num) as Void
  set camera.aspect to aspect.
end

function view(camera as Camera3) as List[Num]
  return Mat4.look_at(camera.position, camera.target, camera.up).
end

function projection(camera as Camera3) as List[Num]
  return Mat4.perspective(camera.fov, camera.aspect, camera.near, camera.far).
end

function view_projection(camera as Camera3) as List[Num]
  return Mat4.multiply(projection(camera), view(camera)).
end

# Projects a world point to normalised device coordinates [x, y, z],
# each in -1..1 (y up, z: -1 near .. 1 far). Raises when the point is
# at the camera plane.
function project(camera as Camera3, point as Vec3) as List[Num]
  let q be Mat4.transform_point(view_projection(camera), point).
  return [q.x, q.y, q.z].
end

# Projects a world point to device pixels for a target of the given
# size (y down). Returns a Vec2.
function to_screen(camera as Camera3, point as Vec3, width as Num, height as Num) as Vec2
  let ndc be project(camera, point).
  return Vec2 { x: (ndc[0] * 0.5 + 0.5) * width, y: (0.5 - ndc[1] * 0.5) * height }.
end

function look_from(camera as Camera3, position as Vec3, target as Vec3) as Void
  set camera.position to position.
  set camera.target to target.
end
