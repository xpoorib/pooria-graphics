# Vector drawing: shapes, transforms, gradients, text — exported as PNG.
use Canvas.
use Color.
use Gradient.
use Path.
use Font.
use Vec2.

function to_num(value as Int) as Num
  return value.
end

let cv be Canvas.make(480, 320).
Canvas.clear(cv, Color.NAVY).

# Gradient background band.
let band be Gradient.linear([0.0, 0.5, 1.0], [Color.NAVY, Color.PURPLE, Color.SKY]).
Canvas.gradient_rect(cv, 0.0, 0.0, 480.0, 60.0, 0.0, 0.0, 480.0, 0.0, band).

# A bezier flower: petals are quadratic curves flattened to polygons.
let flower be Path.make().
Path.move_to(flower, 120.0, 160.0).
Path.quad_to(flower, 90.0, 90.0, 150.0, 90.0).
Path.quad_to(flower, 210.0, 90.0, 180.0, 160.0).
Canvas.polygon(cv, Path.flatten(flower, 16), Color.PINK).
Canvas.circle(cv, 150.0, 160.0, 18.0, Color.YELLOW).

# Transformed sun: save, move, rotate, draw, restore.
Canvas.save(cv).
Canvas.translate(cv, 380.0, 120.0).
Canvas.rotate(cv, 30.0).
Canvas.rect_round(cv, -30.0, -30.0, 60.0, 60.0, 12.0, Color.ORANGE).
Canvas.restore(cv).

# A grid of circles with per-cell alpha, clipped to a rounded panel.
Canvas.save(cv).
Canvas.clip(cv, 40.0, 90.0, 200.0, 180.0).
for row from 0 to 7 do
  for col from 0 to 7 do
    let shade be Color.mix(Color.DARK_GREEN, Color.GREEN, to_num(col) / 7.0).
    Canvas.circle(cv, 60.0 + to_num(col) * 24.0, 110.0 + to_num(row) * 24.0, 8.0, shade).
  end
end
Canvas.restore(cv).
Canvas.rect_round_outline(cv, 40.0, 90.0, 200.0, 180.0, 10.0, Color.WHITE, 2.0).

Canvas.text_left(cv, "POORIA Graphics", 40.0, 290.0, 20.0, Color.WHITE).
Canvas.text_right(cv, "software backend", 440.0, 290.0, 14.0, Color.GOLD).
Canvas.save_image(cv, "examples/vector.png").
print("wrote examples/vector.png").
