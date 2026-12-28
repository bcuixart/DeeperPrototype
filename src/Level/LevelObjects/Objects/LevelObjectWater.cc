#include "LevelObjectWater.hh"

LevelObjectWater::LevelObjectWater(const Vector2& position, float levelMaxWidth, float levelMaxHeight)
{
	SetWaterLevel(255, levelMaxWidth, levelMaxHeight);
}

void LevelObjectWater::Update(const float deltaTime)
{

}

void LevelObjectWater::Render(const float deltaTime) const
{
	DrawRectangleRec(_bounds, { 0, 0, 255, 128 });
}

void LevelObjectWater::SetWaterLevel(uint8_t waterLevel, float levelMaxWidth, float levelMaxHeight)
{
	_bounds.x = 0.0f;
	_bounds.y = (float)waterLevel + kWaterYOffset;
	_bounds.width = levelMaxWidth;
	_bounds.height = levelMaxHeight * 2.0f - _bounds.y;
}