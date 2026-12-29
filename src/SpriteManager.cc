#include "SpriteManager.hh"

SpriteManager* SpriteManager::instance = nullptr;

SpriteManager::SpriteManager()
{
	SpriteManager::instance = this;

	LoadSprites();
}

SpriteManager::~SpriteManager()
{
	SpriteManager::instance = nullptr;

	UnloadSprites();
}

void SpriteManager::LoadSprites()
{
	_sprites[(size_t)SpriteId::MenuCursorTest] = LoadTexture("assets/sprites/menu/Menu_Cursor_Test.png");
	_sprites[(size_t)SpriteId::DogTest_Long] = LoadTexture("assets/sprites/dog/long/Dog_Long_Idle000.png");
	_sprites[(size_t)SpriteId::DogTest_Hairy] = LoadTexture("assets/sprites/dog/hairy/Dog_Hairy_Idle000.png");
	_sprites[(size_t)SpriteId::DogTest_Derpy] = LoadTexture("assets/sprites/dog/derpy/Dog_Derpy_Idle000.png");
	_sprites[(size_t)SpriteId::DogTest_Deeerpy] = LoadTexture("assets/sprites/dog/deeerpy/Dog_Deeerpy_Idle000.png");
	_sprites[(size_t)SpriteId::DogTest_Puppy] = LoadTexture("assets/sprites/dog/puppy/Dog_Puppy_Idle000.png");
	_sprites[(size_t)SpriteId::TilesetGround] = LoadTexture("assets/sprites/tilesets/Tileset_Grass.png");
	_sprites[(size_t)SpriteId::TilesetSand] = LoadTexture("assets/sprites/tilesets/Tileset_Sand.png");
	_sprites[(size_t)SpriteId::TilesetDirt] = LoadTexture("assets/sprites/tilesets/Tileset_Dirt.png");
	_sprites[(size_t)SpriteId::TilesetIce] = LoadTexture("assets/sprites/tilesets/Tileset_Ice.png");
	_sprites[(size_t)SpriteId::TilesetBridge] = LoadTexture("assets/sprites/tilesets/Tileset_Bridge.png");
	_sprites[(size_t)SpriteId::BallTennis] = LoadTexture("assets/sprites/objects/Object_Ball_Tennis.png");
	_sprites[(size_t)SpriteId::Hydrant001] = LoadTexture("assets/sprites/objects/Object_Hydrant001.png");
	_sprites[(size_t)SpriteId::Hydrant001Water] = LoadTexture("assets/sprites/objects/Object_Hydrant001_Water.png");
	_sprites[(size_t)SpriteId::Bench001] = LoadTexture("assets/sprites/deco/Deco_Bench_001.png");
	_sprites[(size_t)SpriteId::DogHouse] = LoadTexture("assets/sprites/objects/Object_DogHouse.png");
	_sprites[(size_t)SpriteId::UmbrellaTall] = LoadTexture("assets/sprites/objects/Object_Umbrella_Tall.png");
	_sprites[(size_t)SpriteId::Bone] = LoadTexture("assets/sprites/objects/Object_Bone.png");
	_sprites[(size_t)SpriteId::BackgroundPark] = LoadTexture("assets/sprites/backgrounds/Background_Park.png");
	_sprites[(size_t)SpriteId::BackgroundHood] = LoadTexture("assets/sprites/backgrounds/Background_Hood.png");
	_sprites[(size_t)SpriteId::BackgroundCity] = LoadTexture("assets/sprites/backgrounds/Background_City.png");
	_sprites[(size_t)SpriteId::BackgroundSnow] = LoadTexture("assets/sprites/backgrounds/Background_Snow.png");
	_sprites[(size_t)SpriteId::BackgroundBeach] = LoadTexture("assets/sprites/backgrounds/Background_Beach.png");

	for (auto& tex : _sprites) SetTextureFilter(tex, TEXTURE_FILTER_POINT); // Important for pixel art
}

void SpriteManager::UnloadSprites()
{
	for (auto& tex : _sprites) UnloadTexture(tex);
}

const Texture2D& SpriteManager::GetTexture(SpriteId id) const 
{
	return _sprites[(size_t)id];
}