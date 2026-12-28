#ifndef LEVELOBJECTWATER_HH
#define LEVELOBJECTWATER_HH

#include "Level/LevelObject.hh"

class LevelObjectWater : public LevelObject {
public:
    LevelObjectWater(const Vector2& position, float levelMaxWidth, float levelMaxHeight);

    void Update(const float deltaTime) override;
    void Render(const float deltaTime) const override;

    void SetWaterLevel(uint8_t waterLevel, float levelMaxWidth, float levelMaxHeight);

    HitboxType GetHitboxType() const override { return HitboxType::Trigger; }

private:
	static constexpr float kWaterYOffset = 0.125f;
};

#endif