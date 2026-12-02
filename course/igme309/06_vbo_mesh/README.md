# 06 vbo_mesh — Day 14, revisited Day 25

## Before you start
Day 14: the mesh from example 05. Day 5: bytes in CPU memory are not bytes on the GPU; something has to copy them.

## What's new
- `ofMesh::draw()` sends every vertex across the bus every frame (the DrawMethods "vertex array").
- `ofVboMesh` uploads once and keeps a copy on the GPU (the "VBO"); drawing only sends "draw buffer 7".
- `vbo = mesh;` is the one copy. The draw-time readout is the lesson: press `v` at 800 × 800.

## Try
1. Read the draw time at 100, 400 and 800 for each mode; plot it on paper.
2. Animate the z of every vertex each frame in both modes. Why does the VBO's advantage shrink?
3. Day 25: what does `ofGLProgrammableRenderer` do with this mesh that the old fixed pipeline did not?
