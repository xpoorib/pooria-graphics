# Mat4: a 4x4 matrix stored as a List[Num] of 16 elements, row-major
# (element [row * 4 + column]), column-vector convention: out = M * v.
# This is the same convention the software 3D pipeline expects, and the
# one OpenGL-style matrices use. Pure POORIA.

use Math.
use Vec3.
use Collections.
use Conversion.

function identity() as List[Num]
  return [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0].
end

function multiply(a as List[Num], b as List[Num]) as List[Num]
  let out as List[Num] be [].
  for row from 0 to 3 do
    for col from 0 to 3 do
      let sum be 0.0.
      for k from 0 to 3 do
        set sum to sum + a[row * 4 + k] * b[k * 4 + col].
      end
      Collections.push(out, sum).
    end
  end
  return out.
end

function translate(x as Num, y as Num, z as Num) as List[Num]
  return [1.0, 0.0, 0.0, x, 0.0, 1.0, 0.0, y, 0.0, 0.0, 1.0, z, 0.0, 0.0, 0.0, 1.0].
end

function scale(x as Num, y as Num, z as Num) as List[Num]
  return [x, 0.0, 0.0, 0.0, 0.0, y, 0.0, 0.0, 0.0, 0.0, z, 0.0, 0.0, 0.0, 0.0, 1.0].
end

# Rotation in degrees, right-handed (positive turns x toward y).
function rotate_x(degrees as Num) as List[Num]
  let r be degrees * Math.PI / 180.0.
  let c be Math.cos(r).
  let s be Math.sin(r).
  return [1.0, 0.0, 0.0, 0.0, 0.0, c, -s, 0.0, 0.0, s, c, 0.0, 0.0, 0.0, 0.0, 1.0].
end

function rotate_y(degrees as Num) as List[Num]
  let r be degrees * Math.PI / 180.0.
  let c be Math.cos(r).
  let s be Math.sin(r).
  return [c, 0.0, s, 0.0, 0.0, 1.0, 0.0, 0.0, -s, 0.0, c, 0.0, 0.0, 0.0, 0.0, 1.0].
end

function rotate_z(degrees as Num) as List[Num]
  let r be degrees * Math.PI / 180.0.
  let c be Math.cos(r).
  let s be Math.sin(r).
  return [c, -s, 0.0, 0.0, s, c, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0].
end

# `position` is where the camera sits, `target` what it looks at, `up`
# the world up vector (usually (0, 1, 0)). The camera looks down -z.
function look_at(position as Vec3, target as Vec3, up as Vec3) as List[Num]
  let forward be Vec3.normalized(Vec3.sub(target, position)).
  let right be Vec3.normalized(Vec3.cross(forward, up)).
  let true_up be Vec3.cross(right, forward).
  return [
    right.x, true_up.x, -forward.x, -Vec3.dot(right, position),
    right.y, true_up.y, -forward.y, -Vec3.dot(true_up, position),
    right.z, true_up.z, -forward.z, -Vec3.dot(Vec3.neg(forward), position),
    0.0, 0.0, 0.0, 1.0].
end

# Perspective projection: vertical field of view in degrees, aspect
# width / height, near and far planes. Clip z in [-w, w] (OpenGL-style),
# so the software pipeline can depth-map with (z_ndc + 1) / 2.
function perspective(fov_degrees as Num, aspect as Num, near as Num, far as Num) as List[Num]
  let f be 1.0 / Math.tan(fov_degrees * Math.PI / 360.0).
  let a be (far + near) / (near - far).
  let b be (2.0 * far * near) / (near - far).
  return [f / aspect, 0.0, 0.0, 0.0, 0.0, f, 0.0, 0.0, 0.0, 0.0, a, b, 0.0, 0.0, -1.0, 0.0].
end

function orthographic(left as Num, right as Num, bottom as Num, top as Num, near as Num, far as Num) as List[Num]
  let a be 2.0 / (right - left).
  let b be 2.0 / (top - bottom).
  let c be -2.0 / (far - near).
  let d be -(right + left) / (right - left).
  let e be -(top + bottom) / (top - bottom).
  let f be -(far + near) / (far - near).
  return [a, 0.0, 0.0, d, 0.0, b, 0.0, e, 0.0, 0.0, c, f, 0.0, 0.0, 0.0, 1.0].
end

# Full 4x4 inverse by Gauss-Jordan elimination. Raises a fault when the
# matrix is singular (determinant zero).
function invert(m as List[Num]) as List[Num]
  let aug as List[Num] be [].
  for row from 0 to 3 do
    for col from 0 to 3 do
      Collections.push(aug, m[row * 4 + col]).
    end
    for col from 0 to 3 do
      if col == row then
        Collections.push(aug, 1.0).
      else
        Collections.push(aug, 0.0).
      end
    end
  end
  for col from 0 to 3 do
    # pivot: first row at or below `col` with a non-zero entry
    let pivot as Int be -1.
    for row from col to 3 do
      if Math.abs(aug[row * 8 + col]) > 0.000000001 then
        set pivot to row.
        break.
      end
    end
    if pivot < 0 then
      raise "Mat4.invert: matrix is singular".
    end
    if pivot != col then
      for k from 0 to 7 do
        let tmp be aug[col * 8 + k].
        set aug[col * 8 + k] to aug[pivot * 8 + k].
        set aug[pivot * 8 + k] to tmp.
      end
    end
    let pivot_value be aug[col * 8 + col].
    for k from 0 to 7 do
      set aug[col * 8 + k] to aug[col * 8 + k] / pivot_value.
    end
    for row from 0 to 3 do
      if row != col then
        let factor be aug[row * 8 + col].
        for k from 0 to 7 do
          set aug[row * 8 + k] to aug[row * 8 + k] - factor * aug[col * 8 + k].
        end
      end
    end
  end
  let out as List[Num] be [].
  for row from 0 to 3 do
    for col from 0 to 3 do
      Collections.push(out, aug[row * 8 + 4 + col]).
    end
  end
  return out.
end


# Transforms a point (implicit w = 1). Returns nil when the resulting
# w is zero (point at infinity); callers that need w use transform_homogeneous.
function transform_point(m as List[Num], point as Vec3) as Vec3
  let w be m[12] * point.x + m[13] * point.y + m[14] * point.z + m[15].
  if Math.abs(w) < 0.000000001 then
    raise "Mat4.transform_point: point maps to infinity".
  end
  return Vec3 {
    x: (m[0] * point.x + m[1] * point.y + m[2] * point.z + m[3]) / w,
    y: (m[4] * point.x + m[5] * point.y + m[6] * point.z + m[7]) / w,
    z: (m[8] * point.x + m[9] * point.y + m[10] * point.z + m[11]) / w}.
end

# Transforms a direction (implicit w = 0): translations do not apply.
function transform_vector(m as List[Num], vector as Vec3) as Vec3
  return Vec3 {
    x: m[0] * vector.x + m[1] * vector.y + m[2] * vector.z,
    y: m[4] * vector.x + m[5] * vector.y + m[6] * vector.z,
    z: m[8] * vector.x + m[9] * vector.y + m[10] * vector.z}.
end

function is_identity(m as List[Num]) as Bool
  let id be identity().
  if len(m) != 16 then
    return false.
  end
  for i from 0 to 15 do
    if m[i] != id[i] then
      return false.
    end
  end
  return true.
end
