# Vec3: a 3D vector. Right-handed world space: x right, y up, z towards
# the viewer (so a camera at the origin looks down -z).

use Math.

type Vec3 { x as Num, y as Num, z as Num }

fix ZERO be Vec3 { x: 0.0, y: 0.0, z: 0.0 }.
fix ONE be Vec3 { x: 1.0, y: 1.0, z: 1.0 }.

function make(x as Num, y as Num, z as Num) as Vec3
  return Vec3 { x: x, y: y, z: z }.
end

function add(a as Vec3, b as Vec3) as Vec3
  return Vec3 { x: a.x + b.x, y: a.y + b.y, z: a.z + b.z }.
end

function sub(a as Vec3, b as Vec3) as Vec3
  return Vec3 { x: a.x - b.x, y: a.y - b.y, z: a.z - b.z }.
end

function scale(v as Vec3, factor as Num) as Vec3
  return Vec3 { x: v.x * factor, y: v.y * factor, z: v.z * factor }.
end

function neg(v as Vec3) as Vec3
  return Vec3 { x: -v.x, y: -v.y, z: -v.z }.
end

function length_squared(v as Vec3) as Num
  return v.x * v.x + v.y * v.y + v.z * v.z.
end

function length(v as Vec3) as Num
  return Math.sqrt(length_squared(v)).
end

function normalized(v as Vec3) as Vec3
  let size be length(v).
  if size <= 0.0 then
    return Vec3 { x: 0.0, y: 0.0, z: 0.0 }.
  end
  return Vec3 { x: v.x / size, y: v.y / size, z: v.z / size }.
end

function distance(a as Vec3, b as Vec3) as Num
  return length(sub(a, b)).
end

function dot(a as Vec3, b as Vec3) as Num
  return a.x * b.x + a.y * b.y + a.z * b.z.
end

function cross(a as Vec3, b as Vec3) as Vec3
  return Vec3 { x: a.y * b.z - a.z * b.y, y: a.z * b.x - a.x * b.z, z: a.x * b.y - a.y * b.x }.
end

function lerp(a as Vec3, b as Vec3, amount as Num) as Vec3
  return Vec3 { x: a.x + (b.x - a.x) * amount, y: a.y + (b.y - a.y) * amount, z: a.z + (b.z - a.z) * amount }.
end

function equal(a as Vec3, b as Vec3) as Bool
  return a.x == b.x and a.y == b.y and a.z == b.z.
end

function to_list(v as Vec3) as List[Num]
  return [v.x, v.y, v.z].
end
