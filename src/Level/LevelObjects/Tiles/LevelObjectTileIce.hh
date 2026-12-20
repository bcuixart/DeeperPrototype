#ifndef LEVELOBJECTTILEICE_HH
#define LEVELOBJECTTILEICE_HH

#include "Level/LevelObjects/Tiles/LevelObjectTile.hh"

class LevelObjectTileIce : public LevelObjectTile {
public:
	LevelObjectTileIce(const Vector2& position);
	~LevelObjectTileIce();

	void Update(const float deltaTime) override;
	void Render(const float deltaTime) const override;

	LevelObjectTileType GetTileType() const override;

	SurfaceType GetSurfaceType() const override { return SurfaceType::SlipperyGround; }

protected:

private:

};

#endif