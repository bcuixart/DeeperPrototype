#include "EditorManager.hh"

EditorManager::EditorManager() :
    _level(nullptr)
{
    _selectedObjectId = kLevelObjectEditorOrder[_selectedObjectEditorOrderIndex];
}

EditorManager::~EditorManager()
{

}

void EditorManager::Update(const float deltaTime)
{
    if (_fileNameEditMode) return;

    // We do not update the level in the editor, as it is not running the game logic. The level is only rendered for editing purposes.
    // _level.Update(deltaTime);

    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) _cam.target.x -= kEditorCamMoveSpeed / _cam.zoom * deltaTime;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) _cam.target.x += kEditorCamMoveSpeed / _cam.zoom * deltaTime;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) _cam.target.y -= kEditorCamMoveSpeed / _cam.zoom * deltaTime;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) _cam.target.y += kEditorCamMoveSpeed / _cam.zoom * deltaTime;

    if (IsKeyPressed(KEY_C)) _cam = _level.FitCameraToBounds(1.0f, 16.0f, 9.0f);
    Vector2 mouseWheel = GetMouseWheelMoveV();
    _cam.offset = { GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };
    _cam.zoom = Clamp(_cam.zoom * powf(1.1f, mouseWheel.y), kEditorCamMinZoom, kEditorCamMaxZoom);

    _mousePosition = GetScreenToWorld2D(GetMousePosition(), _cam);
    _mouseX = (int)floorf(_mousePosition.x);
    _mouseY = (int)floorf(_mousePosition.y);    

    if (IsKeyPressed(KEY_Q)) _selectedObjectEditorOrderIndex = (_selectedObjectEditorOrderIndex + 1) % kLevelObjectEditorOrder.size();
    _selectedObjectId = kLevelObjectEditorOrder[_selectedObjectEditorOrderIndex];

    if (IsKeyPressed(KEY_B)) 
    {
        _selectedBackgroundType = static_cast<LevelBackgroundType>((static_cast<int>(_selectedBackgroundType) + 1) % (int)LevelBackgroundType::Count);
        _level.SetBackground(_selectedBackgroundType);
    }

    if (IsKeyPressed(KEY_M))
    {
		if (_level.GetHasWater()) _level.SetHasWater(false);
		else if (_mouseY >= 0 && _mouseY < kMaxLevelHeight)
        { 
            _level.SetHasWater(true); 
            _level.SetWaterLevel((uint8_t)_mouseY); 
        }
    }

    HandleAddingObjects();
    HandleRemovingObjects();

    _mousePrevX = _mouseX;
    _mousePrevY = _mouseY;
}

void EditorManager::Render(const float deltaTime)
{
    BeginDrawing();
    BeginMode2D(_cam);

    ClearBackground({ 0, 0, 0, 255 });
    _level.RenderBackground(deltaTime);
    _level.RenderEditorGrid(deltaTime);
    _level.RenderObjects(deltaTime);
    _level.RenderEditorDraggingPreview(deltaTime, _selectedObjectId, _mouseX, _mouseY);
    _level.RenderEditorGridBounds(deltaTime);

    if (DEBUG_DRAW_EDITOR_BOUNDS) _level.RenderEditorObjectBounds(deltaTime);

    DrawFPS(-500, -500);

    EndMode2D();
	RenderEditorUI(deltaTime);
    EndDrawing();
}

void EditorManager::RenderEditorUI(const float deltaTime)
{
    const float sw = (float)GetScreenWidth();
    const float sh = (float)GetScreenHeight();

    if (GuiTextBox(Rectangle{ sw - 500.0f, sh - 97.0f, 300.0f, 67.0f }, _fileName, 64, _fileNameEditMode))
    {
        _fileNameEditMode = !_fileNameEditMode;

        return;
    }

	if (GuiButton(Rectangle{ sw - 77.0f, sh - 97.0f, 67.0f, 67.0f }, "Save Level"))
	{
		_fileNameEditMode = false;
		SaveLevelToFile(_fileName);

        return;
	}

    if (GuiButton(Rectangle{ sw - 157.0f, sh - 97.0f, 67.0f, 67.0f }, "Load Level"))
    {
        _fileNameEditMode = false;
        LoadLevelFromFile(_fileName);

        return;
    }
}

void EditorManager::LoadEmptyLevel()
{
	_level.ClearLevel();

	_cam = _level.FitCameraToBounds(1.0f, 16.0f, 9.0f);
}

bool EditorManager::SaveLevelToFile(const std::string& fileName)
{
    size_t size = 0;
    uint8_t* levelStream = _level.WriteLevelToStream(_fileName, size);
    if (!levelStream || size <= 0)
    {
        printf("Error serializing level to stream\n");
        if (levelStream) free(levelStream);
        return false;
    }

    if (!WriteLevelStreamToFile(_fileName, levelStream, size))
    {
        printf("Error saving level to file: %s\n", _fileName);
        free(levelStream);
        return false;
    }

    free(levelStream);
    return true;
}

bool EditorManager::LoadLevelFromFile(const std::string& fileName)
{
	_level.ClearLevel();

    size_t size = 0;
    uint8_t* levelStream = LoadLevelStreamFromFile(_fileName, size);
    if (!levelStream || size <= 0)
    {
        printf("Error reading level stream\n");
		if (levelStream) free(levelStream);
        return false;
    }

    if (!_level.BuildLevelFromStream(levelStream, size))
    {
        printf("Error building level from stream: %s\n", _fileName);
		free(levelStream);
        return false;
    }

	free(levelStream);
    
    _cam = _level.FitCameraToBounds(1.0f, 16.0f, 9.0f);

    return true;
}

void EditorManager::HandleAddingObjects()
{
    if (levelObjectsList.find(_selectedObjectId) == levelObjectsList.end()) return;
    const LevelObjectProperties& properties = levelObjectsList.at(_selectedObjectId);

    if (properties.canBePlacedByDragging)
    {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && (_mousePrevX != _mouseX || _mousePrevY != _mouseY)))
            _level.EditorTryToPlaceObject(_mouseX, _mouseY, _selectedObjectId);
    }
    else
    {
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) _level.EditorTryToPlaceObject(_mouseX, _mouseY, _selectedObjectId);
    }
}

void EditorManager::HandleRemovingObjects()
{
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && (_mousePrevX != _mouseX || _mousePrevY != _mouseY)))
    {
        _level.EditorTryToRemoveObject(_mousePosition, _mouseX, _mouseY);
    }
}