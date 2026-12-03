#pragma once
// atlas/glm.h -- the glm headers the graphics core uses, included the way openFrameworks includes them.
// openFrameworks' ofVectorMath.h defines these two macros before it includes glm. Every file in a
// program must see the same glm settings, so the core defines them too and lessons include this header
// (through atlas/core.h) instead of including glm on their own.
#ifndef GLM_FORCE_CTOR_INIT
#define GLM_FORCE_CTOR_INIT          // glm::vec3 v; starts as zero, glm::mat4 m; as identity
#endif
#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL      // allows the glm/gtx headers
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>   // translate, rotate, scale, perspective, lookAt
#include <glm/gtc/quaternion.hpp>         // glm::quat, angleAxis, slerp, mat4_cast
