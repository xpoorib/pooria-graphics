# Data visualization: a bar chart with a gradient scale, gridlines
# and labels, rendered headlessly and exported as PNG.
use Canvas.
use Color.
use Gradient.
use Font.
use Math.

function to_num(value as Int) as Num
  return value.
end

let values be [42.0, 67.0, 25.0, 88.0, 51.0, 73.0, 33.0].
let labels be ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul"].

let cv be Canvas.make(640, 420).
Canvas.clear(cv, Color.rgb(18, 22, 34)).

# Chart area: x 70..620, y 40..360.
let max_value be 100.0.
let plot_x be 70.0.
let plot_y be 40.0.
let plot_w be 550.0.
let plot_h be 320.0.

# Gridlines every 20 units.
for step from 0 to 5 do
  let y be plot_y + plot_h - (to_num(step) * 20.0 / max_value) * plot_h.
  Canvas.line(cv, plot_x, y, plot_x + plot_w, y, Color.rgb(60, 70, 90), 1.0).
  Canvas.text_left(cv, to_text(step * 20), 20.0, y - 8.0, 12.0, Color.rgb(180, 190, 210)).
end

# Bars with a colour ramp by value.
let ramp be Gradient.linear([0.0, 0.5, 1.0], [Color.TEAL, Color.GREEN, Color.YELLOW]).
for i from 0 to 6 do
  let bar_w be 60.0.
  let gap be (plot_w - to_num(len(values)) * bar_w) / to_num(len(values) - 1).
  let x be plot_x + to_num(i) * (bar_w + gap).
  let h be values[i] / max_value * plot_h.
  Canvas.rect(cv, x, plot_y + plot_h - h, bar_w, h, Gradient.color_at(ramp, values[i] / max_value)).
  Canvas.text_center(cv, labels[i], x + bar_w / 2.0, plot_y + plot_h + 8.0, 14.0, Color.WHITE).
  Canvas.text_center(cv, to_text(Math.trunc(values[i])), x + bar_w / 2.0, plot_y + plot_h - h - 16.0, 13.0, Color.GOLD).
end

Canvas.rect_outline(cv, plot_x, plot_y, plot_w, plot_h, Color.rgb(120, 135, 160), 1.5).
Canvas.text_left(cv, "Monthly signups", 70.0, 8.0, 18.0, Color.WHITE).
Canvas.save_image(cv, "examples/data_viz.png").
print("wrote examples/data_viz.png").
