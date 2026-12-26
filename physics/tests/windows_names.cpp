// Built on Windows only. <windows.h> turns some everyday words, such as `near`, into macros, and that breaks any header
// that uses them as names. So every header must also build after it. NOMINMAX keeps std::min and std::max working;
// define it in your own project too.
#define NOMINMAX
#include <windows.h>
#include "atlas/physics/body2d.h"
#include "atlas/physics/body3d.h"
#include "atlas/physics/bounce2d.h"
#include "atlas/physics/closest.h"
#include "atlas/physics/contacts2d.h"
#include "atlas/physics/contacts3d.h"
#include "atlas/physics/convex2d.h"
#include "atlas/physics/friction2d.h"
#include "atlas/physics/joints2d.h"
#include "atlas/physics/joints3d.h"
#include "atlas/physics/overlap2d.h"
#include "atlas/physics/overlap3d.h"
#include "atlas/physics/pairs2d.h"
#include "atlas/physics/particles.h"
#include "atlas/physics/rays.h"
#include "atlas/physics/shapes.h"
#include "atlas/physics/shapes2d.h"
#include "atlas/physics/springs.h"
#include "atlas/physics/steering.h"
#include "atlas/physics/steps.h"
#include "atlas/physics/sweep2d.h"
#include "atlas/physics/world2d.h"
#include "atlas/physics/world3d.h"
