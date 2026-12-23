# Path: a 2D vector path (move / line / quadratic / cubic / close),
# flattened on demand into a point list for Canvas.polygon / polyline.
# Pure POORIA. Segments are stored as parallel lists so flattening
# stays allocation-light and testable without a canvas.
#
#   let p be Path.make().
#   Path.move_to(p, 0.0, 50.0).
#   Path.cubic_to(p, 20.0, 0.0, 40.0, 100.0, 50.0, 50.0).
#   Canvas.polygon(canvas, Path.flatten(p, 12), Color.RED).

use Collections.
use Math.

# kinds: 0 move, 1 line, 2 quadratic, 3 cubic, 4 close
type Path {
  kinds as List[Int],
  values as List[Num],
  closed as Bool
}

function make() as Path
  return Path { kinds: [], values: [], closed: false }.
end

function move_to(path as Path, x as Num, y as Num) as Void
  Collections.push(path.kinds, 0).
  Collections.push(path.values, x).
  Collections.push(path.values, y).
end

function line_to(path as Path, x as Num, y as Num) as Void
  Collections.push(path.kinds, 1).
  Collections.push(path.values, x).
  Collections.push(path.values, y).
end

function quad_to(path as Path, control_x as Num, control_y as Num, x as Num, y as Num) as Void
  Collections.push(path.kinds, 2).
  Collections.push(path.values, control_x).
  Collections.push(path.values, control_y).
  Collections.push(path.values, x).
  Collections.push(path.values, y).
end

function cubic_to(path as Path, c1_x as Num, c1_y as Num, c2_x as Num, c2_y as Num, x as Num, y as Num) as Void
  Collections.push(path.kinds, 3).
  Collections.push(path.values, c1_x).
  Collections.push(path.values, c1_y).
  Collections.push(path.values, c2_x).
  Collections.push(path.values, c2_y).
  Collections.push(path.values, x).
  Collections.push(path.values, y).
end

function close(path as Path) as Void
  Collections.push(path.kinds, 4).
  set path.closed to true.
end

function is_empty(path as Path) as Bool
  return len(path.kinds) == 0.
end

function segment_count(path as Path) as Int
  return len(path.kinds).
end

# Flatten to a List[Num] of x,y pairs. Curves are sampled at `steps`
# intervals (default 12); lines and moves contribute their endpoint.
# The first move_to sets the start; every subsequent segment appends.
function flatten(path as Path, steps as Int) as List[Num]
  if steps < 1 then
    set steps to 1.
  end
  let out as List[Num] be [].
  let start_x be 0.0.
  let start_y be 0.0.
  let cur_x be 0.0.
  let cur_y be 0.0.
  let idx be 0.
  for k from 0 to len(path.kinds) - 1 do
    let kind be path.kinds[k].
    if kind == 0 then
      set start_x to path.values[idx].
      set start_y to path.values[idx + 1].
      set cur_x to start_x.
      set cur_y to start_y.
      Collections.push(out, cur_x).
      Collections.push(out, cur_y).
      set idx to idx + 2.
    else if kind == 1 then
      set cur_x to path.values[idx].
      set cur_y to path.values[idx + 1].
      Collections.push(out, cur_x).
      Collections.push(out, cur_y).
      set idx to idx + 2.
    else if kind == 2 then
      let cx be path.values[idx].
      let cy be path.values[idx + 1].
      let ex be path.values[idx + 2].
      let ey be path.values[idx + 3].
      for s from 1 to steps do
        let t be to_num(s) / to_num(steps).
        let u be 1.0 - t.
        let px be u * u * cur_x + 2.0 * u * t * cx + t * t * ex.
        let py be u * u * cur_y + 2.0 * u * t * cy + t * t * ey.
        Collections.push(out, px).
        Collections.push(out, py).
      end
      set cur_x to ex.
      set cur_y to ey.
      set idx to idx + 4.
    else if kind == 3 then
      let c1x be path.values[idx].
      let c1y be path.values[idx + 1].
      let c2x be path.values[idx + 2].
      let c2y be path.values[idx + 3].
      let ex be path.values[idx + 4].
      let ey be path.values[idx + 5].
      for s from 1 to steps do
        let t be to_num(s) / to_num(steps).
        let u be 1.0 - t.
        let px be u * u * u * cur_x + 3.0 * u * u * t * c1x + 3.0 * u * t * t * c2x + t * t * t * ex.
        let py be u * u * u * cur_y + 3.0 * u * u * t * c1y + 3.0 * u * t * t * c2y + t * t * t * ey.
        Collections.push(out, px).
        Collections.push(out, py).
      end
      set cur_x to ex.
      set cur_y to ey.
      set idx to idx + 6.
    else if kind == 4 then
      if len(out) >= 2 and (out[len(out) - 2] != start_x or out[len(out) - 1] != start_y) then
        Collections.push(out, start_x).
        Collections.push(out, start_y).
      end
      set cur_x to start_x.
      set cur_y to start_y.
    end
  end
  return out.
end

# Axis-aligned bounds of the flattened path (sampling curves at `steps`).
function bounds(path as Path, steps as Int) as List[Num]
  let pts be flatten(path, steps).
  if len(pts) < 2 then
    return [0.0, 0.0, 0.0, 0.0].
  end
  let min_x be pts[0].
  let max_x be pts[0].
  let min_y be pts[1].
  let max_y be pts[1].
  for i from 1 to len(pts) / 2 - 1 do
    if pts[i * 2] < min_x then
      set min_x to pts[i * 2].
    end
    if pts[i * 2] > max_x then
      set max_x to pts[i * 2].
    end
    if pts[i * 2 + 1] < min_y then
      set min_y to pts[i * 2 + 1].
    end
    if pts[i * 2 + 1] > max_y then
      set max_y to pts[i * 2 + 1].
    end
  end
  return [min_x, min_y, max_x, max_y].
end

# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
