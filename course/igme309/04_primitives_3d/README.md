# 04 primitives_3d — Day 13 (lights: Day 26)

## Before you start
Day 2's `class ofApp : public ofBaseApp` was already inheritance. Day 6's pointers come back with a reason: a `std::vector<Shape>` cannot hold a Box *and* a Sphere, but a vector of `unique_ptr<Shape>` can, and `unique_ptr` deletes for you.

## What's new
- `ofBoxPrimitive`, `ofSpherePrimitive`, `ofIcoSpherePrimitive`, `ofCylinderPrimitive`, `ofPlanePrimitive`: each is an `ofNode` with a mesh, so it has a position and can draw itself or its wireframe.
- `virtual void draw(bool) = 0;` makes `Shape` an interface; `override` makes the compiler check you spelled the signature right.
- `ofEnableDepthTest()`: without it, drawing order decides what is in front.
- Day 26: `ofLight` + `ofEnableLighting()`. Press `l`; the shading is `n · l`, the dot product from day 8.

## Try
1. Add a `Cone` subclass (`ofConePrimitive`, `prim.set(30, 90)`) and push it into the scene.
2. Give `Shape` a virtual `update(float dt)` and make the sphere bob with `sin(igme::now())`.
3. Replace `unique_ptr` with a plain `Shape*` and `new`. Where do you now need `delete`?
