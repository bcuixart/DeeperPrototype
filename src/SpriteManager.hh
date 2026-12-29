#ifndef SPRITEMANAGER_HH
#define SPRITEMANAGER_HH

#include <array>
#include <cstddef>
#include <raylib.h>

enum class SpriteId 
{
    MenuCursorTest,
    DogTest_Long,
    DogTest_Hairy,
    DogTest_Derpy,
    DogTest_Deeerpy,
    DogTest_Puppy,
    TilesetGround,
    TilesetSand,
    TilesetDirt,
    TilesetIce,
    TilesetBridge,
    BallTennis,
    Hydrant001,
    Hydrant001Water,
    Bench001,
    DogHouse,
    UmbrellaTall,
    Bone,
    BackgroundPark,
    BackgroundHood,
    BackgroundCity,
    BackgroundSnow,
    BackgroundBeach,
	Count // Last element to keep track of the number of sprites
};

class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager();

    const Texture2D& GetTexture(SpriteId id) const;

    static SpriteManager* instance;

private:
    void LoadSprites();
    void UnloadSprites();

    std::array<Texture2D, (size_t)SpriteId::Count> _sprites{};
};

#endif