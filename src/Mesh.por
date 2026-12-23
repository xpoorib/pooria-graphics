# Mesh: triangle soup with optional vertex normals and indices.
# Pure POORIA builders; rendering goes through RenderTarget.
#
#   let cube be Mesh.cube(1.0).
#   RenderTarget.render(target, cube, camera, material, lights).
#
# Positions are Vec3 triplets in a flat List[Num]. Indices are 0-based
# vertex ids; when empty, vertices are read sequentially as triangles.

use Vec3.
use Mat4.
use Math.
use Collections.

type Mesh {
  positions as List[Num],
  normals as List[Num],
  indices as List[Int]
}

function make(positions as List[Num], normals as List[Num], indices as List[Int]) as Mesh
  if len(positions) % 3 != 0 then
    raise "Mesh.make: positions must have a multiple of 3 components".
  end
  if len(normals) != 0 and len(normals) != len(positions) then
    raise "Mesh.make: normals must be empty or match positions".
  end
  if len(indices) % 3 != 0 then
    raise "Mesh.make: indices must have a multiple of 3 entries".
  end
  return Mesh { positions: positions, normals: normals, indices: indices }.
end

function vertex_count(mesh as Mesh) as Int
  return len(mesh.positions) / 3.
end

function triangle_count(mesh as Mesh) as Int
  if len(mesh.indices) > 0 then
    return len(mesh.indices) / 3.
  end
  return vertex_count(mesh) / 3.
end

function triangle(vertices as List[Num]) as Mesh
  if len(vertices) != 9 then
    raise "Mesh.triangle: needs exactly 3 vertices (9 components)".
  end
  return Mesh { positions: vertices, normals: [], indices: [] }.
end

# A quad in the XY plane, facing +z, centred at the origin.
function quad(width as Num, height as Num) as Mesh
  let hw be width / 2.0.
  let hh be height / 2.0.
  return Mesh {
    positions: [-hw, -hh, 0.0, hw, -hh, 0.0, hw, hh, 0.0, -hw, hh, 0.0],
    normals: [0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0],
    indices: [0, 1, 2, 0, 2, 3]}.
end

function append_vertex(out as List[Num], x as Num, y as Num, z as Num) as Void
  Collections.push(out, x).
  Collections.push(out, y).
  Collections.push(out, z).
end

function append_normal(out as List[Num], x as Num, y as Num, z as Num) as Void
  Collections.push(out, x).
  Collections.push(out, y).
  Collections.push(out, z).
end

# A cube of side `size`, centred at the origin, with per-face normals
# (flat shading). Winding is counter-clockwise when viewed from outside.
function cube(size as Num) as Mesh
  let h be size / 2.0.
  let positions as List[Num] be [].
  let normals as List[Num] be [].
  let indices as List[Int] be [].
  # faces: (normal, 4 corners, CCW from outside)
  let base be 0.
  # +z
  append_vertex(positions, -h, -h, h). append_normal(normals, 0.0, 0.0, 1.0).
  append_vertex(positions, h, -h, h). append_normal(normals, 0.0, 0.0, 1.0).
  append_vertex(positions, h, h, h). append_normal(normals, 0.0, 0.0, 1.0).
  append_vertex(positions, -h, h, h). append_normal(normals, 0.0, 0.0, 1.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  set base to base + 4.
  # -z
  append_vertex(positions, h, -h, -h). append_normal(normals, 0.0, 0.0, -1.0).
  append_vertex(positions, -h, -h, -h). append_normal(normals, 0.0, 0.0, -1.0).
  append_vertex(positions, -h, h, -h). append_normal(normals, 0.0, 0.0, -1.0).
  append_vertex(positions, h, h, -h). append_normal(normals, 0.0, 0.0, -1.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  set base to base + 4.
  # +x
  append_vertex(positions, h, -h, h). append_normal(normals, 1.0, 0.0, 0.0).
  append_vertex(positions, h, -h, -h). append_normal(normals, 1.0, 0.0, 0.0).
  append_vertex(positions, h, h, -h). append_normal(normals, 1.0, 0.0, 0.0).
  append_vertex(positions, h, h, h). append_normal(normals, 1.0, 0.0, 0.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  set base to base + 4.
  # -x
  append_vertex(positions, -h, -h, -h). append_normal(normals, -1.0, 0.0, 0.0).
  append_vertex(positions, -h, -h, h). append_normal(normals, -1.0, 0.0, 0.0).
  append_vertex(positions, -h, h, h). append_normal(normals, -1.0, 0.0, 0.0).
  append_vertex(positions, -h, h, -h). append_normal(normals, -1.0, 0.0, 0.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  set base to base + 4.
  # +y
  append_vertex(positions, -h, h, h). append_normal(normals, 0.0, 1.0, 0.0).
  append_vertex(positions, h, h, h). append_normal(normals, 0.0, 1.0, 0.0).
  append_vertex(positions, h, h, -h). append_normal(normals, 0.0, 1.0, 0.0).
  append_vertex(positions, -h, h, -h). append_normal(normals, 0.0, 1.0, 0.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  set base to base + 4.
  # -y
  append_vertex(positions, -h, -h, -h). append_normal(normals, 0.0, -1.0, 0.0).
  append_vertex(positions, h, -h, -h). append_normal(normals, 0.0, -1.0, 0.0).
  append_vertex(positions, h, -h, h). append_normal(normals, 0.0, -1.0, 0.0).
  append_vertex(positions, -h, -h, h). append_normal(normals, 0.0, -1.0, 0.0).
  Collections.push(indices, base). Collections.push(indices, base + 1). Collections.push(indices, base + 2).
  Collections.push(indices, base). Collections.push(indices, base + 2). Collections.push(indices, base + 3).
  return Mesh { positions: positions, normals: normals, indices: indices }.
end

# A right cylinder of `radius` and `height`, centred at the origin,
# with `segments` sides and flat side normals (caps omitted).
function cylinder(radius as Num, height as Num, segments as Int) as Mesh
  if segments < 3 then
    raise "Mesh.cylinder: segments must be at least 3".
  end
  let positions as List[Num] be [].
  let normals as List[Num] be [].
  let indices as List[Int] be [].
  for i from 0 to segments do
    let angle be to_num(i) * 360.0 / to_num(segments).
    let radians be angle * Math.PI / 180.0.
    let cx be radius * Math.cos(radians).
    let cz be radius * Math.sin(radians).
    let nx be Math.cos(radians).
    let nz be Math.sin(radians).
    append_vertex(positions, cx, -height / 2.0, cz). append_normal(normals, nx, 0.0, nz).
    append_vertex(positions, cx, height / 2.0, cz). append_normal(normals, nx, 0.0, nz).
  end
  for i from 0 to segments - 1 do
    let a be i * 2.
    let b be a + 1.
    let c2 be a + 2.
    let d be a + 3.
    Collections.push(indices, a). Collections.push(indices, b). Collections.push(indices, d).
    Collections.push(indices, a). Collections.push(indices, d). Collections.push(indices, c2).
  end
  return Mesh { positions: positions, normals: normals, indices: indices }.
end

# Applies a Mat4 to every vertex (positions and normals transformed
# and renormalised; normals use the inverse-transpose approximation
# of the linear part, exact for rotations and uniform scale).
function transform(mesh as Mesh, matrix as List[Num]) as Mesh
  let positions as List[Num] be [].
  for i from 0 to vertex_count(mesh) - 1 do
    let p be Vec3.make(mesh.positions[i * 3], mesh.positions[i * 3 + 1], mesh.positions[i * 3 + 2]).
    let q be Mat4.transform_point(matrix, p).
    Collections.push(positions, q.x).
    Collections.push(positions, q.y).
    Collections.push(positions, q.z).
  end
  let normals as List[Num] be [].
  if len(mesh.normals) == len(mesh.positions) then
    for i from 0 to vertex_count(mesh) - 1 do
      let n be Vec3.normalized(Mat4.transform_vector(matrix, Vec3.make(mesh.normals[i * 3], mesh.normals[i * 3 + 1], mesh.normals[i * 3 + 2]))).
      Collections.push(normals, n.x).
      Collections.push(normals, n.y).
      Collections.push(normals, n.z).
    end
  end
  return Mesh { positions: positions, normals: normals, indices: mesh.indices }.
end

function moved(mesh as Mesh, x as Num, y as Num, z as Num) as Mesh
  return transform(mesh, Mat4.translate(x, y, z)).
end

function scaled(mesh as Mesh, factor as Num) as Mesh
  return transform(mesh, Mat4.scale(factor, factor, factor)).
end

# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
