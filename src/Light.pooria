# Light: directional or point lights for the software 3D pipeline.
# Pure POORIA records; RenderTarget flattens them for the native call.

use Vec3.
use Color.

type Light {
  kind as Int,
  vector as Vec3,
  color as Int,
  intensity as Num
}

# kind 0: `direction` points TOWARDS the light (normalised on use).
function directional(color as Int, intensity as Num, direction as Vec3) as Light
  return Light { kind: 0, vector: direction, color: color, intensity: intensity }.
end

# kind 1: a point at `position`.
function point(color as Int, intensity as Num, position as Vec3) as Light
  return Light { kind: 1, vector: position, color: color, intensity: intensity }.
end
