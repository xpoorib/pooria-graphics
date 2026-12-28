# Material: how a mesh is shaded. Pure POORIA record.

use Color.

type Material {
  color as Int,
  diffuse as Num,
  ambient as Num,
  wireframe as Bool,
  cull_backface as Bool
}

function make(color as Int, diffuse as Num, ambient as Num) as Material
  return Material { color: color, diffuse: diffuse, ambient: ambient, wireframe: false, cull_backface: false }.
end

function flat(color as Int) as Material
  return make(color, 1.0, 0.0).
end

# diffuse 0: the colour shows regardless of light (emissive-like).
function unlit(color as Int) as Material
  return make(color, 0.0, 1.0).
end

function shaded(color as Int) as Material
  return make(color, 1.0, 0.15).
end

function wireframe(color as Int) as Material
  return Material { color: color, diffuse: 0.0, ambient: 1.0, wireframe: true, cull_backface: false }.
end
