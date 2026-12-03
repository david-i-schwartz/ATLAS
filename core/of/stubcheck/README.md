# Check build shims

Used only when CMake is configured with `-DATLAS_ENGINE=stub`. That build compiles `core/of/` against the
openFrameworks API stub in `course/igme309/tools/ofstub` so the core can be compiled and run headless in CI,
where openFrameworks is not installed. The stub keeps its glm subset in one file; these two headers make the
real glm include paths resolve to it. A real openFrameworks build never sees this folder.
