#include "LevelObjectTileIce.hh"

LevelObjectTileIce::LevelObjectTileIce(const Vector2& position) : LevelObjectTile(position)
{

}

LevelObjectTileIce::~LevelObjectTileIce()
{

}

void LevelObjectTileIce::Update(const float deltaTime)
{
}

void LevelObjectTileIce::Render(const float deltaTime) const
{
    const Texture2D& tex = AssetManager::instance->GetTexture(TextureId::TilesetIce);

    int col = _spriteIndex % 7;
    int row = _spriteIndex / 7;

    const float tile_size = 16;
    Rectangle src = { col * tile_size, row * tile_size, tile_size, tile_size };
    Rectangle dst = { _bounds.x, _bounds.y, 1.0f, 1.0f };

    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

LevelObjectTileType LevelObjectTileIce::GetTileType() const
{
	return LevelObjectTileType::Ice;
}

