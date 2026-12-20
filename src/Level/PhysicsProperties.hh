#ifndef PHYSICSPROPERTIES_HH
#define PHYSICSPROPERTIES_HH

#include <unordered_map>

enum class HitboxType {
	Solid,				// Fully solid, does not move, can be dug (Tiles)
	SolidMaybeSloped,   // Fully solid, does not move, can be dug (Sloped tiles that may or may not act as actual slopes)
	SolidBreakable,     // Fully solid, does not move, can be destroyed, can be dug (Sand tiles)
	SemisolidTotal,     // Only solid from top for all objects, does not move, can be dug (Semisolid tiles)
	SemisolidPartial,   // Only solid from top for entities, also solid from sides for dynamic objects, does not move, can be dug (Most decorative objects)
	Entity,             // Only solid from top for other entities, can move and be affected by forces, but not solid, can be dug (Dogs, cats, etc.)
	Dynamic,            // Can move and be affected by forces, but not solid (Balls, etc.)
	Trampoline,			// Cannot move, only affects entities from top (Trampolines, duh.)
	ForceField,         // Cannot move, not solid (Force fields, etc.)
	Trigger,            // Cannot move, not solid but can trigger events (Bones, small bushes, etc.)
};

enum class SurfaceType { 
	None, 
	FlatGround, 
	SlipperyGround, 
	SlopedLeftGround, 
	SlopedRightGround, 
	Count 
};

const std::unordered_map<SurfaceType, float> surfaceFrictionMap = {
	{ SurfaceType::None, 0.0f },
	{ SurfaceType::FlatGround, 0.05f },
	{ SurfaceType::SlipperyGround, 0.75f },
	{ SurfaceType::SlopedLeftGround, 0.05f },
	{ SurfaceType::SlopedRightGround, 0.05f }
};

const std::unordered_map<SurfaceType, float> surfaceWalkAccelerationMap = {
	{ SurfaceType::None, 0.0f },
	{ SurfaceType::FlatGround, 0.0f },
	{ SurfaceType::SlipperyGround, 0.45f },
	{ SurfaceType::SlopedLeftGround, 0.0f },
	{ SurfaceType::SlopedRightGround, 0.0f }
};

#endif