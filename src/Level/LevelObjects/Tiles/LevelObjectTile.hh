#ifndef LEVELOBJECTTILE_HH
#define LEVELOBJECTTILE_HH

#include <cstdint>

#include "Level/LevelObject.hh"

enum class LevelObjectTileType { None, Ground, Slope, Sand, Dirt, Ice, Bridge };
enum class SlopeOrientation { None, RisingRight, RisingLeft, FallingRight, FallingLeft };

class LevelObjectTile : public LevelObject {
public:
	LevelObjectTile(const Vector2& position);
	~LevelObjectTile();

	void Update(const float deltaTime) override;
	void Render(const float deltaTime) const override;

	HitboxType GetHitboxType() const override { return HitboxType::Solid; }

	virtual LevelObjectTileType GetTileType() const;

	virtual SlopeOrientation GetSlopeOrientation() const { return SlopeOrientation::None; }

	virtual void SetSpriteIndex(uint8_t idx);
	uint8_t GetSpriteIndex() const;

protected:
	int _groundTileType = 0;

	uint8_t _spriteIndex = 0;

private:

};

#endif