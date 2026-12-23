# Profiler: native raster counters plus POORIA-side timings.
#
#   Profiler.snapshot()          # Map[Text, Int]: draws, pixels, ...
#   Profiler.reset()
#   let r be Profiler.measure("draw", function() as Any ... end).
#   Profiler.timings()           # Map[Text, Num]: last elapsed ms per name

use Time.
use Collections.

native pgx_stats() as Map[Text, Int].
native pgx_reset_stats() as Void.

let timings_map as Map[Text, Num] be {}.

function snapshot() as Map[Text, Int]
  return pgx_stats().
end

function reset() as Void
  pgx_reset_stats().
  set timings_map to {}.
end

# Runs fn and records how long it took (milliseconds, Time.now_ms).
# Returns whatever fn returned.
function measure(name as Text, fn as Func) as Any
  let start be Time.now_ms().
  let result be fn().
  set timings_map[name] to to_num(Time.now_ms() - start).
  return result.
end

# Last elapsed time recorded for `name`, or 0.0 if never measured.
function last(name as Text) as Num
  if not Collections.has(timings_map, name) then
    return 0.0.
  end
  return timings_map[name].
end

function timings() as Map[Text, Num]
  return timings_map.
end

# Local Int -> Num widening (the prelude to_num converts Text).
function to_num(value as Int) as Num
  return value.
end
