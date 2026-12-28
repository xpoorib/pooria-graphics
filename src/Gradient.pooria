# Gradient: a multi-stop linear colour ramp. Pure POORIA.
#
#   let g be Gradient.linear([0.0, 0.5, 1.0], [Color.BLACK, Color.RED, Color.WHITE]).
#   let mid be Gradient.color_at(g, 0.5).

use Color.

type Gradient {
  positions as List[Num],
  colors as List[Int]
}

# positions must be sorted, within 0..1, and match colors in count.
function make(positions as List[Num], colors as List[Int]) as Gradient
  if len(positions) != len(colors) then
    raise "Gradient.make: positions and colours must have the same count".
  end
  if len(positions) < 2 then
    raise "Gradient.make: a gradient needs at least two stops".
  end
  for i from 1 to len(positions) - 1 do
    if positions[i] < positions[i - 1] then
      raise "Gradient.make: stop positions must be sorted".
    end
  end
  return Gradient { positions: positions, colors: colors }.
end

function linear(positions as List[Num], colors as List[Int]) as Gradient
  return make(positions, colors).
end

function two(from_color as Int, to_color as Int) as Gradient
  return Gradient { positions: [0.0, 1.0], colors: [from_color, to_color] }.
end

# Colour at t in 0..1 (clamped). Between stops, channels interpolate.
function color_at(gradient as Gradient, t as Num) as Int
  if t <= gradient.positions[0] then
    return gradient.colors[0].
  end
  if t >= gradient.positions[len(gradient.positions) - 1] then
    return gradient.colors[len(gradient.colors) - 1].
  end
  for i from 1 to len(gradient.positions) - 1 do
    if t <= gradient.positions[i] then
      let span be gradient.positions[i] - gradient.positions[i - 1].
      let local be 0.0.
      if span > 0.0 then
        set local to (t - gradient.positions[i - 1]) / span.
      end
      return Color.mix(gradient.colors[i - 1], gradient.colors[i], local).
    end
  end
  return gradient.colors[len(gradient.colors) - 1].
end
