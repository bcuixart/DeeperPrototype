#ifndef PHYSICSMANAGER_HH
#define PHYSICSMANAGER_HH

#include <vector>
#include <algorithm>
#include <raylib.h>
#include <cstdint>
#include <cassert>

class Level;
class LevelObject;

struct SurfaceProperties
{
    float groundFriction;
    float walkAccelerationTime;
};

class PhysicsManager {
public:
	PhysicsManager(Level* level);
	~PhysicsManager();

	void Update(const float deltaTime);

    void RegisterObject(LevelObject* object);
    void UnregisterObject(LevelObject* object);

	void SetHasWater(const bool hasWater) { _hasWater = hasWater; }
	void RegisterWater(LevelObject* water) { _waterObject = water; }

    float GetObjectWaterSubmersion(const LevelObject* o) const;

    LevelObject* GetDugObjectAt(const Vector2& position, LevelObject* digger) const;

    bool IsTestObjectInValidPosition(const LevelObject* testObj) const;

    static constexpr float kGravity = 25.0f;

    static constexpr float kTerminalVelocityX = 30.0f;
	static constexpr float kTerminalVelocityY = 30.0f;

    static constexpr float kMaxMoveStep = 0.2f;

    static constexpr float kTerrainVelocityDecay = 0.25f;
    static constexpr float kTerrainVelocityDecayLimit = 1.0f;
    static constexpr float kTerrainMoveMinVelocity = 1.0f;

    static constexpr float kGroundTolerance = 0.02f;

	static constexpr float kFrictionStopVelocity = 0.05f;

    static constexpr float kMinTrampolineBounceVelocity = 10.0f;

    static constexpr float kTestTolerance = 0.01f;

protected:
    
private:
    void ApplyGravity(const std::vector<LevelObject*>& objects, const float deltaTime);

    void ApplyForceFields(const std::vector<LevelObject*>& objects, const float deltaTime);

    void MoveAndResolveMovement(const std::vector<LevelObject*>& objects, const float deltaTime, bool affectedByPartialSemisolidsX, bool checkSemisolidPartialBottom, bool affectedByEntitiesTop);

    void MoveAndResolveCollisionsX(LevelObject* object, const float deltaTime, bool afectedByPartialSemisolids);
    bool SweepX(const Rectangle& bounds, float dx, LevelObject* stillObject, float& tOut);

    bool MoveAndResolveCollisionsY(LevelObject* object, const float deltaTime, bool checkSemisolidPartialBottom, bool affectedByEntitiesTop, float groundMargin);
    bool SweepY(const Rectangle& bounds, float dy, LevelObject* stillObject, float& tOut);
    bool SweepYSlope(const Rectangle& bounds, float dy, LevelObject* slopeObject, float& tOut);
    bool SweepYOnlyFromTop(const Rectangle& startBounds, float dy, LevelObject* stillObject, float& tOut);
    bool CheckAndResolveCollisionYSlope(LevelObject* slopeObject, LevelObject* movingObject, float prevVelocityY, float groundMargin, bool wasGrounded, bool& outCancelWholeMove);
    bool ResolveSlopesY(LevelObject* object, float prevVelocityY, float groundMargin);   // returns true if the whole move must be canceled

    LevelObject* FindBlockingSolidY(const LevelObject* ignore, const Rectangle& bounds, float proposedY, bool movingDown) const;

    void MoveAndResolveObjectInTerrain(LevelObject* object, const float deltaTime);
    void MoveObjectInTerrain(LevelObject* object, uint8_t tX, uint8_t tY, const float deltaTime);

    void CheckOverlaps(const std::vector<LevelObject*>& listA, const std::vector<LevelObject*>& listB);
    void CheckOverlapsSelf(const std::vector<LevelObject*>& list);

    void ApplyGroundPhysics(const std::vector<LevelObject*>& objects, const float deltaTime);

	void ApplyWaterPhysics(const std::vector<LevelObject*>& objects, const float deltaTime);

    bool CanObjectBeDug(LevelObject* object, const Vector2& position, LevelObject* digger) const;
    bool CanSlopedObjectBeDug(LevelObject* object, const Vector2& position) const;

    void RemoveObjectFromList(std::vector<LevelObject*>& list, LevelObject* obj);

    Level* _level;

    std::vector<LevelObject*> _solidObjects;
    std::vector<LevelObject*> _solidMaybeSlopedObjects;
    std::vector<LevelObject*> _solidBreakableObjects;
    std::vector<LevelObject*> _semisolidTotalObjects;
    std::vector<LevelObject*> _semisolidPartialObjects;
    std::vector<LevelObject*> _entityObjects;
    std::vector<LevelObject*> _dynamicObjects;
    std::vector<LevelObject*> _trampolineObjects;
    std::vector<LevelObject*> _forceFieldObjects;
    std::vector<LevelObject*> _triggerObjects;

	bool _hasWater = false;
	LevelObject* _waterObject{ nullptr };
};

#endif