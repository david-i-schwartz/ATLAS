# 19 integrators — Days 28–29

## Before you start
Day 20: velocity is the derivative of position, and the accumulator loop from example 14. Day 7: force is a vector. Day 28: `F = m a` gives acceleration as a function of position.

## What's new
- One ODE, four steppers. Explicit Euler updates position with the old velocity; semi-implicit with the new one; Verlet moves with the old acceleration, then updates velocity with the average of the old and new ones; RK4 averages four slope estimates.
- The score is energy drift: a closed system should keep `KE + PE` constant. Press `-` until the orbit runs at 5 Hz and watch explicit Euler spiral outward while semi-implicit and Verlet merely wobble.
- Projectile mode has a closed-form answer, so the y error is in pixels.
- Spring mode (`3`) is four copies of one block on a spring with no friction, one row per method. The hollow circle is the exact answer, and the two gray lines are the farthest a real block goes. Explicit Euler passes them within a few swings.

## Try
1. Rank the four methods by drift at 5, 30 and 240 Hz. Which one buys the most per step?
2. Add drag `-k v` to `accel` (it now needs `v` too; change the signature) and see which integrators care.
3. Make the orbit elliptical by scaling the initial speed by 1.3 and find the method that still closes the loop.
4. In spring mode at 5 Hz, raise `K` in `ofApp.h` until semi-implicit Euler blows up. Compare the value with the rule `h * sqrt(K) < 2`.
