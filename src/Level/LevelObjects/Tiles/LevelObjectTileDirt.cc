#include "LevelObjectTileDirt.hh"

LevelObjectTileDirt::LevelObjectTileDirt(const Vector2& position) : LevelObjectTile(position)
{

}

LevelObjectTileDirt::~LevelObjectTileDirt()
{

}

void LevelObjectTileDirt::Update(const float deltaTime)
{
}

void LevelObjectTileDirt::Render(const float deltaTime) const
{
    const Texture2D& tex = AssetManager::instance->GetTexture(TextureId::TilesetDirt);

    int col = _spriteIndex % 7;
    int row = _spriteIndex / 7;

    const float tile_size = 16;
    Rectangle src = { col * tile_size, row * tile_size, tile_size, tile_size };
    Rectangle dst = { _bounds.x, _bounds.y, 1.0f, 1.0f };

    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

LevelObjectTileType LevelObjectTileDirt::GetTileType() const
{
	return LevelObjectTileType::Dirt;
}

void LevelObjectTileDirt::HitByMovingObjectX(LevelObject* movingObject, float movingObjectPrevVelocityX)
{
    if (!movingObject) return;
    if (fabs(movingObjectPrevVelocityX) < movingObject->GetInteractionVelocityX()) return;

    movingObject->OnEnteredTerrain(static_cast<int>(_bounds.x), static_cast<int>(_bounds.y), movingObjectPrevVelocityX, movingObject->GetVelocityY(), false);
}

void LevelObjectTileDirt::HitByMovingObjectY(LevelObject* movingObject, float movingObjectPrevVelocityY)
{
    if (!movingObject) return;
    if (fabs(movingObjectPrevVelocityY) < movingObject->GetInteractionVelocityY()) return;

    movingObject->OnEnteredTerrain(static_cast<int>(_bounds.x), static_cast<int>(_bounds.y), movingObject->GetVelocityX(), movingObjectPrevVelocityY, false);
}

void LevelObjectTileDirt::OnDug(LevelObject* digger)
{
    // Speed is 0 because the dog sets its own speed. This value does not matter here.
    digger->OnEnteredTerrain(static_cast<int>(_bounds.x), static_cast<int>(_bounds.y), 0.0f, 0.0f, true);
}
