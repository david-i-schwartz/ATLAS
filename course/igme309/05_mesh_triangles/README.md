# 05 mesh_triangles — Day 14

## Before you start
Day 5's index math: a vertex array plus an index array is the same trick as `y * w + x`. Day 7: a vertex is a position vector.

## What's new
- `ofMesh`: `addVertex`, `addColor`, `addIndex`. Indices let five vertices make three triangles with no duplicates.
- This *is* the DrawMethods slide (`float vertices[]`, `unsigned short indices[]`) in OF clothing.
- `addTriangle(i, i+1, i+n)`: a grid cell is two triangles; the loop writes the index array for you.

## Try
1. Build a quad from two triangles with 4 vertices and 6 indices.
2. Reverse one triangle's winding (`i+1, i, i+n`) and watch it vanish when you enable `glEnable(GL_CULL_FACE)`.
3. Add `mesh.addNormal(glm::vec3(0,0,1))` per vertex, then add the light from example 04.
