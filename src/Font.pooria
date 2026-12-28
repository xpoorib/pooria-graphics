# Font: the dependency-free vector font shipped with the software
# backend. Glyphs are strokes on a 5x7 grid covering printable ASCII;
# text is drawn as lines, so it scales without a raster atlas. Full
# TrueType shaping stays with pooria-game / pooria-ui — this font is
# for headless, export and shader-friendly work.
#
#   Font.has('A')          # true
#   Font.text_width("Hi", 14.0)
#   Canvas.text(cv, "Hi", 10.0, 10.0, 14.0, Color.WHITE).

native pgx_font_has(code_point as Int) as Bool.
native pgx_font_text_width(text as Text, size as Num) as Num.

function has(code_point as Int) as Bool
  return pgx_font_has(code_point).
end

function text_width(text as Text, size as Num) as Num
  return pgx_font_text_width(text, size).
end
