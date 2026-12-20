#ifndef ASSETMANAGER_HH
#define ASSETMANAGER_HH

#include <array>
#include <cstddef>
#include <raylib.h>

enum class TextureId 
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
	Count // Last element to keep track of the number of textures
};

class AssetManager {
public:
    AssetManager();
    ~AssetManager();

    const Texture2D& GetTexture(TextureId id) const;

    static AssetManager* instance;

private:
    void LoadTextures();
    void UnloadTextures();

    std::array<Texture2D, (size_t)TextureId::Count> _textures{};
};

#endif