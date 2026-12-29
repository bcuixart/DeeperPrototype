#ifndef GAMEMANAGER_HH
#define GAMEMANAGER_HH

#include <iostream>
#include <sstream>
#include <vector> 
#include <array>
#include <algorithm> 
#include <memory> 
#include <string>

#include "SpriteManager.hh"
#include "InputManager.hh"
#include "Network/NetworkManager.hh"
#include "Network/ClockSync.hh"
#include "Network/RemoteInputBuffer.hh"
#include "Network/Transport/LagSimTransport.hh"
#include "Level/LevelManager.hh"
#include "Level/LevelNetworkSync.hh"
#include "Level/RoundManager.hh"
#include "Level/MatchManager.hh"
#include "Menu/MenuManager.hh"
#include "Menu/LobbyEvents.hh"
#include "Utils/DeterministicRNG.hh"

using namespace std;

constexpr float kFixedDeltaTime = 1.0f / 60.0f;

#define EDITOR_ENABLED 1

#ifdef EDITOR_ENABLED
#include "Editor/EditorManager.hh"
void EditorArgumentProvided();
#endif

enum class GameState {
	MAIN_MENU,
	PLAYER_SETTINGS,
	LOBBY,
	LEVEL,
	BETWEEN_ROUNDS,
	FINAL,
#ifdef EDITOR_ENABLED
	EDITOR,
	EDITOR_PLAYTEST
#endif
};

struct NetLaunchOptions
{
    enum class Mode { Offline, Host, Join };
    Mode mode = Mode::Offline;
    std::string address = "127.0.0.1";
    uint16_t port = 7777;
    LagSimSettings lag;
    bool lagEnabled = false;
};

class GameManager {
public:
	GameManager();
	~GameManager();

	void Update(const float deltaTime);
	void Render(const float deltaTime);

	void PollNetwork();
	void PollInputToAddPlayers();

	bool TryToRemovePlayer(uint8_t playerNum);

	void OnPlayerSelectedStartGame() { _playerSelectedStartGame = true; };

	void SetPlayerDogType(uint8_t playerNum, uint8_t dogType) { if (playerNum < _playersActive) _playerInfo[playerNum].dogType = dogType; }

	float GetTimeScale() const;
	void SetNetLaunchOptions(const NetLaunchOptions& options) { _netOptions = options; }

	void StartLevelFromMain(const std::string& levelName);

	void OnLobbyAdjustOption(int slot, LobbyOption option, int delta);

	void OnLobbyPickDogType(int slot, uint8_t dogType);
	void OnLobbyStartPressed(int slot);

	void OnScore(uint8_t slot, int points);
	void AnnounceRoundEnd();
	void OnRoundEndReceived(uint32_t endTick, const std::array<uint16_t, MAX_PLAYERS>& scores);
	void DrawRoundOverlay() const;

	void DrawPlaytestOverlay() const;

	void OnResultsPickLevel(int slot, uint8_t levelId);
	void OnResultsBack(int slot);

	static GameManager* instance;

protected:

private:
	void SimulateTick(const std::array<uint8_t, MAX_PLAYERS>& slotInput, float deltaTime);
	void ReplayTick(uint32_t tick);

	void Update_PlayerSettings(const float deltaTime);

	bool TryToAddPlayer(PlayerControllerType type, uint8_t gamepadIndex);

	bool IsControllerTypeInUse(PlayerControllerType type) const;
	bool AnyGamepadButtonPressed(int gamepadIndex) const;
	void CheckForDisconnectedGamepadPlayers();

	void OnStartGamePressed();

	void EnterOnlineLobby();
	void LeaveOnline();

	void StartOfflineLevel(const std::string& levelName);
	void StartOnlineLevel(const LevelStartInfo& info);
	void BeginLevel(const std::string& levelName, const LevelPlayers& players, uint32_t seed, uint32_t roundTicks);

	void StartPlaytestLevel();
	void EndPlaytestLevel();

	void Update_Lobby(const float deltaTime);
	void DrawLobbyPanel() const;
	void HostStartMatch();
	void ReturnToPlayerSettings();

	void UpdateRoundEndHold();
	void Update_Results(const float deltaTime);
	void PollResultsInput();
	void HostShowResults();
	void EnterResultsPhase();
	void HostStartNextRound(uint8_t levelId);
	void HostBackToLobby();
	void HostHandleIntent(const GameEventMsg& ev);
	void ClientHandleEvent(const GameEventMsg& ev);
	bool IsMyWinner() const;
	void DrawResultsPanel() const;

	float RenderDecayScale(const LevelObject* b) const;

	void UpdateOnlineMenu(const LobbyState& lobby, const float deltaTime);
	void EnterLobbyPhase();

	std::array<uint8_t, MAX_PLAYERS> BuildSlotInput();

	GameState _gameState;
	std::array<PlayerInfo, MAX_LOCAL_PLAYERS> _playerInfo;
	std::array<uint8_t, MAX_LOCAL_PLAYERS> _slotOfLocalPlayers;

	NetLaunchOptions _netOptions;
	uint32_t _levelTick = 0;
	RemoteInputBuffer _remoteInputs;
	std::vector<uint8_t> _mySlots;

	ClockSync _clockSync;
	uint32_t _inputLookups = 0;
	uint32_t _inputMisses = 0;

	static constexpr uint32_t kInputHistory = 64;
	std::array<std::array<uint8_t, MAX_PLAYERS>, kInputHistory> _usedInputs{};

	std::unique_ptr<SpriteManager> _spriteManager = nullptr;
	std::unique_ptr<InputManager> _inputManager = nullptr;
	std::unique_ptr<NetworkManager> _networkManager = nullptr;
	std::unique_ptr<MenuManager> _menuManager = nullptr;
	std::unique_ptr<LevelManager> _levelManager = nullptr;
	std::unique_ptr<RoundManager> _roundManager = nullptr;
	std::unique_ptr<MatchManager> _matchManager = nullptr;
	std::unique_ptr<LevelNetworkSync> _levelNetworkSync = nullptr;
#ifdef EDITOR_ENABLED
	std::unique_ptr<EditorManager> _editorManager = nullptr;
#endif

	uint8_t _playersActive;

	bool _playerSelectedStartGame = false;

	uint32_t _phaseTicks = 0;
	uint32_t _menuTick = 0;
	std::array<bool, kMaxSlots> _slotGone{};

	bool _nextRoundQueued = false;

	static constexpr uint32_t kRoundEndHoldTicks = 90;
	static constexpr uint32_t kMinResultsTicks   = 180;
	static constexpr uint32_t kPickTimeoutTicks  = 20 * 60;
	static constexpr uint32_t kFinalHoldTicks    = 10 * 60;
};

#endif