# Pure-POORIA colour tests (also pass with the stock `por`).
use Color.

assert(Color.red(0x11223344) == 17, "red channel").
assert(Color.green(0x11223344) == 34, "green channel").
assert(Color.blue(0x11223344) == 51, "blue channel").
assert(Color.alpha(0x11223344) == 68, "alpha channel").
assert(Color.rgb(17, 34, 51) == 0x112233FF, "rgb packs channels").
assert(Color.rgba(17, 34, 51, 68) == 0x11223344, "rgba packs channels").
assert(Color.with_alpha(Color.RED, 128) == 0xE6293C80, "with_alpha replaces alpha").
assert(Color.mix(Color.BLACK, Color.WHITE, 0.5) == 0x7F7F7FFF, "mix halfway truncates").
assert(Color.mix(Color.RED, Color.BLUE, 0.0) == Color.RED, "mix at 0 keeps from").
assert(Color.mix(Color.RED, Color.BLUE, 1.0) == Color.BLUE, "mix at 1 keeps to").
assert(Color.fade(Color.WHITE, 1.0) == 0xFFFFFF00, "fade to transparent").
assert(Color.fade(Color.WHITE, 0.0) == Color.WHITE, "fade 0 keeps colour").
assert(Color.lighten(Color.BLACK, 1.0) == Color.WHITE, "lighten to white").
assert(Color.darken(Color.WHITE, 1.0) == Color.BLACK, "darken to black").
assert(Color.hsv(0.0, 1.0, 1.0) == 0xFF0000FF, "hsv red").
assert(Color.hsv(120.0, 1.0, 1.0) == 0x00FF00FF, "hsv green").
assert(Color.hsv(240.0, 1.0, 1.0) == 0x0000FFFF, "hsv blue").
assert(Color.hsv(360.0, 1.0, 1.0) == 0xFF0000FF, "hsv hue wraps").
assert(Color.hsv(0.0, 0.0, 0.5) == 0x7F7F7FFF, "hsv grey").
print("color ok").
