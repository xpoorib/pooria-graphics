# Color: colours are Int values written as 0xRRGGBBAA, y-down graphics
# conventions. Pure POORIA (no natives) so it can be used anywhere,
# including by pooria-game and pooria-ui wrappers.
#
#   let sky be Color.rgb(102, 191, 255).
#   let half be Color.fade(Color.RED, 0.5).

use Math.

fix WHITE be 0xFFFFFFFF.
fix BLACK be 0x000000FF.
fix CLEAR be 0x00000000.
fix LIGHT_GRAY be 0xC8C8C8FF.
fix GRAY be 0x828282FF.
fix DARK_GRAY be 0x3C3C46FF.
fix RED be 0xE6293CFF.
fix ORANGE be 0xFF9F1CFF.
fix YELLOW be 0xFFD93DFF.
fix GREEN be 0x3DDC84FF.
fix DARK_GREEN be 0x1B7F4BFF.
fix TEAL be 0x2EC4B6FF.
fix SKY be 0x66BFFFFF.
fix BLUE be 0x2D7DFFFF.
fix NAVY be 0x16213EFF.
fix PURPLE be 0x9B5DE5FF.
fix MAGENTA be 0xFF00B4FF.
fix CYAN be 0x00E5FFFF.
fix PINK be 0xFF6FB5FF.
fix BROWN be 0x8B5E3CFF.
fix GOLD be 0xF2B705FF.

function rgb(red as Int, green as Int, blue as Int) as Int
  return (red * 16777216 + green * 65536 + blue * 256 + 255).
end

function rgba(red as Int, green as Int, blue as Int, alpha as Int) as Int
  return (red * 16777216 + green * 65536 + blue * 256 + alpha).
end

function red(color as Int) as Int
  return color / 16777216.
end

function green(color as Int) as Int
  return (color / 65536) % 256.
end

function blue(color as Int) as Int
  return (color / 256) % 256.
end

function alpha(color as Int) as Int
  return color % 256.
end

function with_alpha(color as Int, alpha_value as Int) as Int
  return (red(color) * 16777216 + green(color) * 65536 + blue(color) * 256 + alpha_value).
end

# amount 0 keeps the colour, 1 makes it fully transparent.
function fade(color as Int, amount as Num) as Int
  if amount <= 0.0 then
    return color.
  end
  if amount >= 1.0 then
    return (red(color) * 16777216 + green(color) * 65536 + blue(color) * 256).
  end
  return (red(color) * 16777216 + green(color) * 65536 + blue(color) * 256 + Math.trunc(to_num(alpha(color)) * (1.0 - amount))).
end

# amount 0 is `from`, amount 1 is `to`. Channels interpolate linearly.
function mix(from_color as Int, to_color as Int, amount as Num) as Int
  if amount <= 0.0 then
    return from_color.
  end
  if amount >= 1.0 then
    return to_color.
  end
  return rgba(
    Math.trunc(to_num(red(from_color)) + (to_num(red(to_color)) - to_num(red(from_color))) * amount),
    Math.trunc(to_num(green(from_color)) + (to_num(green(to_color)) - to_num(green(from_color))) * amount),
    Math.trunc(to_num(blue(from_color)) + (to_num(blue(to_color)) - to_num(blue(from_color))) * amount),
    Math.trunc(to_num(alpha(from_color)) + (to_num(alpha(to_color)) - to_num(alpha(from_color))) * amount)).
end

# amount 0 keeps the colour, 1 is white.
function lighten(color as Int, amount as Num) as Int
  return mix(color, rgba(255, 255, 255, alpha(color)), amount).
end

# amount 0 keeps the colour, 1 is black.
function darken(color as Int, amount as Num) as Int
  return mix(color, rgba(0, 0, 0, alpha(color)), amount).
end

# hue in degrees (any value, wraps), saturation and value in 0..1.
function hsv(hue as Num, saturation as Num, value as Num) as Int
  let h be hue.
  while h < 0.0 do
    set h to h + 360.0.
  end
  while h >= 360.0 do
    set h to h - 360.0.
  end
  let s be saturation.
  if s < 0.0 then
    set s to 0.0.
  end
  if s > 1.0 then
    set s to 1.0.
  end
  let v be value.
  if v < 0.0 then
    set v to 0.0.
  end
  if v > 1.0 then
    set v to 1.0.
  end
  let c be v * s.
  let sector be h / 60.0.
  let frac be sector - to_num(Math.floor(sector)).
  let x be c * (1.0 - Math.abs(frac * 2.0 - 1.0)).
  let r be 0.0.
  let g be 0.0.
  let b be 0.0.
  if h < 60.0 then
    set r to c.
    set g to x.
  else if h < 120.0 then
    set r to x.
    set g to c.
  else if h < 180.0 then
    set g to c.
    set b to x.
  else if h < 240.0 then
    set g to x.
    set b to c.
  else if h < 300.0 then
    set r to x.
    set b to c.
  else
    set r to c.
    set b to x.
  end
  let m be v - c.
  return rgba(Math.trunc((r + m) * 255.0), Math.trunc((g + m) * 255.0), Math.trunc((b + m) * 255.0), 255).
end


# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
