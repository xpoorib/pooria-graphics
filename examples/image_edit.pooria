# Image editing pipeline: invert, grayscale, blur, blend, export.
# Run with: por-pgx run examples/image_edit.por
use Image.
use Color.

# A synthetic 64x64 test pattern: red top-left, green top-right,
# blue bottom-left, white bottom-right, with a black cross.
let img be Image.make(64, 64, Color.WHITE).
for y from 0 to 63 do
  for x from 0 to 63 do
    if x < 32 and y < 32 then
      Image.set_pixel(img, x, y, Color.RED).
    end
    if x >= 32 and y < 32 then
      Image.set_pixel(img, x, y, Color.GREEN).
    end
    if x < 32 and y >= 32 then
      Image.set_pixel(img, x, y, Color.BLUE).
    end
  end
end
for i from 0 to 63 do
  Image.set_pixel(img, i, 31, Color.BLACK).
  Image.set_pixel(img, 31, i, Color.BLACK).
end
Image.save(img, "examples/test_pattern.png").

# Save the original, then invert in place and save again.
Image.save(img, "examples/test_pattern_original.png").
Image.invert(img).
Image.save(img, "examples/test_pattern_inverted.png").

Image.grayscale(img).
Image.save(img, "examples/test_pattern_grayscale.png").

Image.blur(img, 2).
Image.save(img, "examples/test_pattern_blurred.png").

let hist be Image.histogram(img).
print(to_text("histogram bins: " + to_text(len(hist)))).
let total be 0.
for bin in hist do
  set total to total + bin.
end
print(to_text("pixels counted: " + to_text(total))).
