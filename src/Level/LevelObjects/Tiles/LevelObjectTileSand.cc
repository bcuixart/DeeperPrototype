#include "LevelObjectTileSand.hh"
#include "Level/Level.hh"

LevelObjectTileSand::LevelObjectTileSand(const Vector2& position, Level* level) : LevelObjectTile(position)
{
    _level = level;
}

LevelObjectTileSand::~LevelObjectTileSand()
{

}

void LevelObjectTileSand::Update(const float deltaTime)
{
}

void LevelObjectTileSand::Render(const float deltaTime) const
{
    if (_isBroken) return;

    const Texture2D& tex = AssetManager::instance->GetTexture(TextureId::TilesetSand);

    int col = _spriteIndex % 7;
    int row = _spriteIndex / 7;

    const float tile_size = 16;
    Rectangle src = { col * tile_size, row * tile_size, tile_size, tile_size };
    Rectangle dst = { _bounds.x, _bounds.y, 1.0f, 1.0f };

    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

LevelObjectTileType LevelObjectTileSand::GetTileType() const
{
	return LevelObjectTileType::Sand;
}

void LevelObjectTileSand::BreakableBreak(const LevelObject* other)
{
    if (_isBroken) return;
    if (!_level->ManagerCanApplyBreak(other)) return; // Only host or local player can break tiles

    NetworkSetBroken(true);

    _level->ManagerNotifyScore(other, 1);
}

void LevelObjectTileSand::NetworkSetBroken(bool broken)
{
    if (_isBroken == broken) return;

    _isBroken = broken;
    _level->UpdateAutotileNeighbors((int)GetPosition().x, (int)GetPosition().y, 1);
}