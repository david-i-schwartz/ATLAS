# 16 easing_lerp — Day 22

## Before you start
Day 7: `a + t * (b - a)` is a vector expression; `glm::mix` is its name. Day 3: a function. New today: a lambda is a function you can store in a variable, and `std::function` is its type. Patch kit: *Functions as values*.

## What's new
- A tween is three numbers: start time, duration, and a curve. `u` is raw time 0..1; `e = ease(u)` is reshaped time; the position is `mix(a, b, e)`.
- The eases live in a `std::vector` of `(name, function)` pairs, so the slider picks one by index.
- `ofxGui`: `ofParameter<float>` becomes a slider, `ofxButton` fires a listener. Needs `ofxGui` in `addons.make`.

## Try
1. Add `easeOutBounce` (look up the piecewise formula) to the vector; nothing else should change.
2. Tween the color too: `a.getLerped(b, e)`.
3. Chain two tweens: when the first ends, start the second from where it stopped.
