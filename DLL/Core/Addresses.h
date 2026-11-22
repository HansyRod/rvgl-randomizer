#pragma once
#include <cstdint>
#if !defined(RVGL_RANDOMIZER_USE_PLATFORM_ADDRESS_RESOLVER)
#include <windows.h>
#endif

// ============================================================================
// Addresses.h
//
// RVA constants for all hooked and read functions/globals in RVGL.
// These are relative virtual addresses — offsets from the start of rvgl.exe.
//
// To update after an RVGL update:
//   1. Open the new rvgl.exe in Ghidra.
//   2. Find each function listed below.
//   3. Replace the constant with the new RVA (address shown in Ghidra
//      minus the image base, which is 0x00400000 for RVGL).
// ============================================================================

// ----------------------------------------------------------------------------
// Functions
// ----------------------------------------------------------------------------

// MainGameLoop(int argc, char** argv) and its per-frame SDL event pump.
constexpr uint32_t RVA_MAIN_GAME_LOOP = 0x00002ec0;
constexpr uint32_t RVA_PROCESS_SDL_EVENTS = 0x00002980;

// Window mode: native SDL transitions, Video Settings, and focus-loss handling.
// ApplyWindowMode - applies the fullscreen flag and selected native display mode.
constexpr uint32_t RVA_APPLY_WINDOW_MODE = 0x001397c0;

// RefreshWindowLayout - reads window/drawable dimensions and updates cameras and menus.
constexpr uint32_t RVA_REFRESH_WINDOW_LAYOUT = 0x00139750;

// BuildVideoSettingsMenu - registers the native Video Settings rows.
constexpr uint32_t RVA_BUILD_VIDEO_SETTINGS_MENU = 0x00154030;

// DrawMenuRow - draws a localized label for a native menu row.
constexpr uint32_t RVA_DRAW_MENU_ROW = 0x00147050;

// Normal game-state loops, entered after content loading has completed.
// Frontend initialization selects Menu_UpdateLoop (void()) at 0x00543B67.
constexpr uint32_t RVA_MENU_UPDATE_LOOP = 0x00143d60;
constexpr uint32_t RVA_IN_RACE_GAME_LOOP = 0x0005a2b0;

// Pause/results menu and the native fade-out/restart request.
// BuildInRaceMenu - registers the rows shown in the pause/results menu.
constexpr uint32_t RVA_BUILD_IN_RACE_MENU = 0x00142ed0;

// HandleInRaceMenuAction - processes navigation and confirmation in the pause/results menu.
constexpr uint32_t RVA_HANDLE_IN_RACE_MENU_ACTION = 0x00142c70;

// SetRaceState - changes the race state and initializes its fade transition.
// State 3 begins the fade-out used before a requested restart.
constexpr uint32_t RVA_SET_RACE_STATE = 0x0008a560;

// LoadVanillaCarPool — loads the built-in car pool into memory.
// Ghidra signature: bool __fastcall LoadVanillaCarPool(void)
constexpr uint32_t RVA_LOAD_VANILLA_CAR_POOL   = 0x0003F140;

// LoadCustomCarPool — loads the custom car pool into memory.
// Ghidra signature: void LoadCustomCarPool (void)
constexpr uint32_t RVA_LOAD_CUSTOM_CAR_POOL = 0x0003fac0;

// DirScan_Next — returns the next VFS directory entry.
// Used by the custom-car hook to skip unconfigured folders before RVGL
// reallocates the car pool and loads their files.
// Ghidra signature: DirEntry* DirScan_Next (DirScanState*)
constexpr uint32_t RVA_DIR_SCAN_NEXT = 0x00137250;

// DirScan_Open — initializes a physical or VFS directory scan.
// Ghidra signature: bool DirScan_Open (DirScanState*, const char*, bool)
constexpr uint32_t RVA_DIR_SCAN_OPEN = 0x00137120;

// CreateCarbox — sets up the frontend textures for car selection.
// Ghidra signature: void __fastcall CreateCarbox(void* param_1)
constexpr uint32_t RVA_CREATE_CARBOX = 0x001570d0;

// LoadTextureByName - receives a file path and loads a texture to a given slot id.
constexpr uint32_t RVA_LOAD_TEXTURE_BY_NAME = 0x000962d0;

// SyncCarInfoFromPhysics - Runs when a car instance is initialized,
// copies parameters back from physics object into CarInfo.
constexpr uint32_t RVA_SYNC_CAR_INFO_FROM_PHYSICS = 0x0003c330;

// ParseParametersTxt - Parses the basic metadata when loading a car.
constexpr uint32_t RVA_PARSE_PARAMETERS_TXT = 0x0003b6c0;

// LoadVanillaTracks — loads the vanilla tracks into memory using the default folder paths.
// Ghidra signature: void LoadVanillaTracks(void)
constexpr uint32_t RVA_LOAD_VANILLA_TRACKS = 0x00052190;

// LoadCustomTracks — scans the game folders and loads the custom tracks into memory.
// Ghidra signature: void LoadCustomTracks(void)
constexpr uint32_t RVA_LOAD_CUSTOM_TRACKS = 0x00052280;

// UpdateLevelMusic — selects the current level's custom music or Redbook track.
// Ghidra signature: void UpdateLevelMusic(void)
constexpr uint32_t RVA_UPDATE_LEVEL_MUSIC = 0x0005f690;

// LoadDefaultCups — loads the vanilla cups into memory using the default folder paths.
// Ghidra signature: void LoadDefaultCups(void)
constexpr uint32_t RVA_LOAD_VANILLA_CUPS = 0x0004bae0;

// LoadCustomCups — scans the game folders and loads the custom cups into memory.
// Ghidra signature: void LoadCustomCups(void)
constexpr uint32_t RVA_LOAD_CUSTOM_CUPS = 0x0004bb80;

// Cup_InitializeAndValidateAll - validates and updates unlock state for all cups.
constexpr uint32_t RVA_CUP_INITIALIZE_AND_VALIDATE_ALL = 0x0004bf30;

// Cup_ValidateAndCheckUnlock - validates one cup and updates its isUnlocked flag.
constexpr uint32_t RVA_CUP_VALIDATE_AND_CHECK_UNLOCK = 0x00048840;

// UpdateCarSelectability - Based on the obtainCondition of each car,
// manipulates the "selectableByPlayer" flag.
constexpr uint32_t RVA_UPDATE_CAR_SELECTABILITY = 0x0003bdf0;

// GetProfileIndex - Returns the index of the profile by name.
constexpr uint32_t RVA_GET_PROFILE_INDEX = 0x00074890;

// Profile_CreateOrLoad - Creates or loads a profile by display name.
constexpr uint32_t RVA_PROFILE_CREATE_OR_LOAD = 0x00075500;

// Profile_LoadAndReset - Loads a profile and resets state.
constexpr uint32_t RVA_PROFILE_LOAD_AND_RESET = 0x000753c0;

// LoadSettingsFromIni - Loads the INI file and stores settings in global variables in memory.
constexpr uint32_t RVA_LOAD_SETTINGS_FROM_INI = 0x0007a6a0;

// Ini_SaveProfile - saves the base-game profile INI file.
constexpr uint32_t RVA_INI_SAVE_PROFILE = 0x0007bcb0;

// VFS_ResolvePath - resolves a VFS-relative path to the active install path.
// This handles both classic installs and launcher installs using -prefpath.
constexpr uint32_t RVA_VFS_RESOLVE_PATH = 0x00134c30;

// Track_ApplyCustomUnlock - Update a track's unlock status based on its obtain condition and the player's profile.
constexpr uint32_t RVA_TRACK_APPLY_CUSTOM_UNLOCK = 0x00053ba0;

// Track_FileExists - returns true when the track's .inf exists in the VFS.
constexpr uint32_t RVA_TRACK_FILE_EXISTS = 0x00053470;

// Track_ReversedDirExists - returns true when levels/<folder>/reversed exists.
constexpr uint32_t RVA_TRACK_REVERSED_DIR_EXISTS = 0x000526a0;

// CheckIfTierChampionshipWon - returns true if championship for given difficulty has been beaten
constexpr uint32_t RVA_CHECK_IF_TIER_CHAMPIONSHIP_WON = 0x0004a250;

// CheckIfTierTimeTrialsBeaten - returns true if normal time trial for all tracks in the given difficulty has been beaten
constexpr uint32_t RVA_CHECK_IF_TIER_TIME_TRIALS_BEATEN = 0x00049f50;

// CheckIfTierPracticeStarsFound - returns true if practice stars for all tracks in the given difficulty have been found
constexpr uint32_t RVA_CHECK_IF_TIER_PRACTICE_STARS_FOUND = 0x0004a110;

// checkIfTierSingleRacesWon - returns true if single races for all tracks in the given difficulty have been won
constexpr uint32_t RVA_CHECK_IF_TIER_SINGLE_RACES_WON = 0x0004a1b0;

// InitCarPhysicsBlock - Initializes the physics object for a car
constexpr uint32_t RVA_INIT_CAR_PHYSICS_BLOCK = 0x0003c580;

// Token_Matches - String comparison function used when reading from parameters file
constexpr uint32_t RVA_TOKEN_MATCHES = 0x00133ef0;

// ReadTokenFloat - Reads a float value from a file
constexpr uint32_t RVA_READ_TOKEN_FLOAT = 0x001345e0;

// ReadTokenInt - Reads an integer value from a file
constexpr uint32_t RVA_READ_TOKEN_INT = 0x001346e0;

// ReadTokenBool - Reads a boolean value from a file
constexpr uint32_t RVA_READ_TOKEN_BOOL = 0x001343c0;

// DrawPostRaceLeaderboard - Draws the results table after finishing a race.
constexpr uint32_t RVA_DRAW_POST_RACE_LEADERBOARD = 0x00061370;

// UpdateTimeTrialLeaderboards - saves time trial leaderboard entries and sets
// challenge progress flags when challenge times are beaten.
constexpr uint32_t RVA_UPDATE_TIME_TRIAL_LEADERBOARDS = 0x00075900;

// Pickup_CollectProgressObject - handles collectible pickup effects and sets
// practice / Stunt Arena progress.
constexpr uint32_t RVA_PICKUP_COLLECT_PROGRESS_OBJECT = 0x000CD420;

// Engine_UpdateRaceProgress - updates lap/race state and sets single-race win progress.
constexpr uint32_t RVA_ENGINE_UPDATE_RACE_PROGRESS = 0x001257E0;

// Cup_OnStageFinished - handles final cup result and sets championship progress.
constexpr uint32_t RVA_CUP_ON_STAGE_FINISHED = 0x0004B800;

// Cup_GenerateOpponentGrid - builds the persistent championship participant table.
constexpr uint32_t RVA_CUP_GENERATE_OPPONENT_GRID = 0x000493D0;

// BuildGrid - prepares the next championship race and adds its participants.
constexpr uint32_t RVA_BUILD_GRID = 0x00049DC0;

// UpdateCupPostRaceProgress - championship post-race points/standings state machine.
constexpr uint32_t RVA_UPDATE_CUP_POST_RACE_PROGRESS = 0x0004A420;

// DrawCupStandingsTable - draws the championship post-race standings table.
constexpr uint32_t RVA_DRAW_CUP_STANDINGS_TABLE = 0x00060730;

// ResetCurrentTrackSelectionState - clears the active track folder and participant counters.
constexpr uint32_t RVA_RESET_CURRENT_TRACK_SELECTION_STATE = 0x0004F350;

// Race_TeardownAndSave - tears down the active race and saves progress/session output.
constexpr uint32_t RVA_RACE_TEARDOWN_AND_SAVE = 0x00055810;

// Level_DestroyAndFree - destroys and frees the loaded level.
constexpr uint32_t RVA_LEVEL_DESTROY_AND_FREE = 0x00055330;

// Loads the next race from PlayerRaceInfo after cup stage transitions.
constexpr uint32_t RVA_LOAD_NEXT_RACE_FROM_PLAYER_RACE_INFO = 0x00006B40;

// DrawProgressTable - draws the frontend profile progress table panel.
constexpr uint32_t RVA_DRAW_PROGRESS_TABLE = 0x00154870;

// DrawPreRaceSummary - draws the summary panel shown before a race.
constexpr uint32_t RVA_DRAW_PRE_RACE_SUMMARY = 0x00155700;

// CarSelectionHandler - draws the selected car's name and statistics.
constexpr uint32_t RVA_CAR_SELECTION_HANDLER = 0x00158a50;

// Start-race frontend menu builder and action handler.
constexpr uint32_t RVA_BUILD_START_RACE_MENU = 0x0015E730;
constexpr uint32_t RVA_HANDLE_START_RACE_MENU_ACTION = 0x0015E880;

// BuildMainMenu - registers the native main-menu rows before the mod adds its entry.
constexpr uint32_t RVA_BUILD_MAIN_MENU = 0x00144900;

// HandleMainMenuAction - handles main-menu navigation before borrowed labels are restored.
constexpr uint32_t RVA_HANDLE_MAIN_MENU_ACTION = 0x00144810;

// ActivateMenuDisplaySlot - starts a frontend display slot's transition to another panel.
constexpr uint32_t RVA_ACTIVATE_MENU_DISPLAY_SLOT = 0x00144e30;

// Input_GetTextInput - returns pending UTF-8 text or editing commands from the native input system.
constexpr uint32_t RVA_INPUT_GET_TEXT_INPUT = 0x0012a670;

// SDL_GetKeyboardState - import thunk returning the current scancode states and their count.
constexpr uint32_t RVA_SDL_GET_KEYBOARD_STATE = 0x0019d7d8;

// SDL_GetModState - import thunk returning the active keyboard modifier flags.
constexpr uint32_t RVA_SDL_GET_MOD_STATE = 0x0019d7d0;

// SDL_GetClipboardText - import thunk returning allocated UTF-8 text; release it with SDL_free.
constexpr uint32_t RVA_SDL_GET_CLIPBOARD_TEXT = 0x0019d800;

// SDL_free - import thunk releasing memory allocated by SDL, including clipboard text.
constexpr uint32_t RVA_SDL_FREE = 0x0019d5b0;

// SDL_GetDesktopDisplayMode - import thunk returning a monitor's desktop display mode.
constexpr uint32_t RVA_SDL_GET_DESKTOP_DISPLAY_MODE = 0x0019d7f8;

// SDL_GetError - import thunk returning the calling thread's SDL error text.
constexpr uint32_t RVA_SDL_GET_ERROR = 0x0019d7e8;

// SDL_LockMutex - import thunk acquiring an opaque SDL mutex.
constexpr uint32_t RVA_SDL_LOCK_MUTEX = 0x0019d688;

// SDL_UnlockMutex - import thunk releasing an opaque SDL mutex.
constexpr uint32_t RVA_SDL_UNLOCK_MUTEX = 0x0019d5c0;

// SDL_MinimizeWindow - RVGL's import thunk, used as the window-minimize hook target.
constexpr uint32_t RVA_SDL_MINIMIZE_WINDOW = 0x0019d680;

// Options frontend menu builder.
constexpr uint32_t RVA_BUILD_OPTIONS_MENU = 0x00154700;
constexpr uint32_t RVA_HANDLE_OPTIONS_MENU_ACTION = 0x00154680;

// Game Settings builder, shared by frontend and in-race Options.
constexpr uint32_t RVA_BUILD_GAME_SETTINGS_MENU = 0x00150aa0;

// Registers one MenuItemDescriptor in the currently active frontend menu slot.
constexpr uint32_t RVA_REGISTER_MENU_ITEM_IN_ACTIVE_MENU = 0x001453B0;

// Shared frontend menu action handler for up/down/left/right/back navigation.
constexpr uint32_t RVA_HANDLE_GENERIC_MENU_ACTION = 0x00146CF0;

// RegisterFinishTime - adds a car to the 30-entry race result table.
constexpr uint32_t RVA_REGISTER_FINISH_TIME = 0x000F0890;

// SetCarBehaviourState - switches a live car entity between native behavior states.
constexpr uint32_t RVA_SET_CAR_BEHAVIOUR_STATE = 0x000EFD50;

// UI_SetPostRacePopup - shows the bottom-center race finish notification.
constexpr uint32_t RVA_UI_SET_POST_RACE_POPUP = 0x00068200;

// Track_LoadProgressFromFile - loads one track's profile progress flags.
constexpr uint32_t RVA_TRACK_LOAD_PROGRESS_FROM_FILE = 0x00074db0;

constexpr uint32_t RVA_RACE_SESSION_SETUP = 0x00050700;
constexpr uint32_t RVA_SETUP_ALL_RACE_CARS = 0x0004F7B0;
constexpr uint32_t RVA_RANDOMIZE_CAR_PICKS = 0x0004FB30;
constexpr uint32_t RVA_ASSIGN_START_POSITIONS = 0x0004F980;
constexpr uint32_t RVA_ADD_PARTICIPANT_AND_COUNT = 0x0004f1f0;
constexpr uint32_t RVA_UPDATE_RACE_POSITIONS = 0x000075F0;

constexpr uint32_t RVA_CREATE_CAR_ENTITY       = 0x000F03A0;
constexpr uint32_t RVA_COMPUTE_SPAWN_ORIENT    = 0x000A71D0;
constexpr uint32_t RVA_SET_CAR_TRANSFORM       = 0x000A76F0;
constexpr uint32_t RVA_GET_COLLISION_GRID_CELL_INDEX = 0x0011AB80;
constexpr uint32_t RVA_TRACE_SEGMENT_COLLISION_GRID = 0x0011E790;
// Checks a query point against every waypoint-associated race-route OBB.
constexpr uint32_t RVA_FIND_TRACK_ZONE_FOR_CAR_BRUTE_FORCE = 0x0000FFB0;

// Runtime route-section graph loaded from the current track's .pan file.
constexpr uint32_t RVA_ROUTE_SECTION_COUNT = 0x002E3AE8;
constexpr uint32_t RVA_ROUTE_SECTIONS = 0x002E3AF0;

constexpr uint32_t RVA_LOAD_OBJECTS_FROM_FOB = 0x000eb940;
constexpr uint32_t RVA_CREATE_OBJECT_FROM_FOB = 0x000eb740;

// Numeric value menu controls
constexpr uint32_t RVA_DRAW_NUMERIC_MENU_VALUE = 0x0014c2e0;
constexpr uint32_t RVA_DECREMENT_NUMERIC_MENU_VALUE = 0x00147000;
constexpr uint32_t RVA_INCREMENT_NUMERIC_MENU_VALUE = 0x00146fb0;

// Render functions
constexpr uint32_t RVA_DRAW_UI_TEXT = 0x00092150;
constexpr uint32_t RVA_DRAW_SPRITE_2D = 0x000628b0;
constexpr uint32_t RVA_UI_DRAW_ROUNDED_RECT = 0x00148640;
constexpr uint32_t RVA_SETUP_GL_RENDER_STATE = 0x00091f60;
constexpr uint32_t RVA_FLUSH_DEFERRED_UI_BATCHES = 0x00082e40;

// Shared menu/race fade and UI rendering step, after graphics initialization.
constexpr uint32_t RVA_UPDATE_RACE_STATE = 0x0008a5d0;

// Loading screens present directly, without calling UpdateRaceState.
constexpr uint32_t RVA_SCREENSHOT_AND_FRAME_END = 0x00139bc0;

// Checks whether a track should be selectable/visible in the current frontend mode.
constexpr uint32_t RVA_TRACK_IS_AVAILABLE_FOR_FRONTEND = 0x000548d0;

// Counts visible UTF-8 characters while ignoring combining marks.
constexpr uint32_t RVA_UTF8_VISIBLE_CHAR_COUNT = 0x00133aa0;

// String_LastCharPos - returns a byte offset at a native display-character boundary.
// Negative character indices count backwards from the end, as used by Join Game editing.
constexpr uint32_t RVA_STRING_LAST_CHAR_POS = 0x00133900;

// u8_check - import thunk for libunistring's UTF-8 validator.
// Returns null for valid UTF-8, otherwise a pointer to the first invalid byte.
constexpr uint32_t RVA_UTF8_CHECK = 0x0019d968;


// ----------------------------------------------------------------------------
// Globals
// ----------------------------------------------------------------------------

// Native fullscreen byte; 1 includes both exclusive and desktop fullscreen.
constexpr uint32_t RVA_FULLSCREEN_FLAG = 0x0025c020;

// Native -nores byte; 1 selects desktop fullscreen without a resolution change.
constexpr uint32_t RVA_NORES_FLAG = 0x002e3436;

// SDL_Window pointer variable. Dereference once to obtain the opaque window handle.
constexpr uint32_t RVA_SDL_WINDOW = 0x0aa85df0;

// SDL_mutex pointer variable. Dereference once for loading/render synchronization.
constexpr uint32_t RVA_RENDER_MUTEX = 0x002e3090;

// Native byte set while window layout is updated under the render mutex.
constexpr uint32_t RVA_RENDER_UPDATING_FLAG = 0x002e308c;

// Native loading-thread service callback. LevelLoad sets this while drawing
// loading frames and clears it before returning to normal menu/race rendering.
constexpr uint32_t RVA_LOADING_FRAME_CALLBACK = 0x002e3098;

// Pointer to the CarInfo array (DAT_006fab50).
// Dereference to get the base address of the car pool.
constexpr uint32_t RVA_CAR_TABLE   = 0x002FAB50;

// Number of cars currently in the pool (DAT_006fab58).
// Includes both vanilla (49) and any loaded custom cars.
constexpr uint32_t RVA_CAR_COUNT   = 0x002FAB58;

// Pointer table of 49 "cars/<name>" path strings used by LoadVanillaCarPool.
// Each entry points to a null-terminated string in .rdata.
// Override pointers before LoadVanillaCarPool to replace base cars.
constexpr uint32_t RVA_VANILLA_CAR_PATHS = 0x002720a0;

// Pointer to g_VanillaTrackArray (DAT_0065fe20).
constexpr uint32_t RVA_VANILLA_TRACKS_TABLE   = 0x0025fe20;

// Pointer to g_CustomTrackArray (DAT_00f3f9a0).
constexpr uint32_t RVA_CUSTOM_TRACKS_TABLE   = 0x00b3f9a0;

// Number of tracks currently in the track pool.
// Includes both vanilla (21) and custom tracks.
constexpr uint32_t RVA_TRACK_COUNT   = 0x002e34d0;

// Pointer to the CupProfile array - with DC data.
// Index 0 is the Bronze Cup, index 1 is the Silver Cup, etc.
constexpr uint32_t RVA_DC_CUP_ARRAY = 0x0025ee38;

// Pointer to the CupProfile array - with vanilla (non-DC) data.
// First entry of the array is empty, index 1 is the Bronze Cup, etc.
constexpr uint32_t RVA_VANILLA_CUP_ARRAY = 0x0025f4a0;

// Global variable for CupDC setting. If enabled, DC Cups are used and DC Cars can be loaded into championships.
constexpr uint32_t RVA_CUP_DC = 0x00b4349e;

// Global setting that enables or disables random skins.
constexpr uint32_t RVA_RANDOM_SKINS_ENABLED = 0x00b434a2;

// Number of loaded custom cup profiles.
constexpr uint32_t RVA_CUSTOM_CUPS_COUNT = 0x002fbbc0;

// Pointer to the dynamically allocated custom cup profile array.
constexpr uint32_t RVA_CUSTOM_CUP_ARRAY = 0x002fbbc8;

// Global variable for the current game mode
constexpr uint32_t RVA_GAME_MODE = 0x002e34c0;

// Pointer to the native race-transition request integer, consumed by InRaceGameLoop.
// Dereference this global before writing the request; 6 requests a race restart.
constexpr uint32_t RVA_RACE_TRANSITION_REQUEST_PTR = 0x002a65e0;

// Pointer to the native replay-playback flag, separate from the selected game mode.
constexpr uint32_t RVA_REPLAY_PLAYBACK_FLAG_PTR = 0x002a7530;

// Pointer to the active profile progress cache. In Stunt Arena this points to
// a block whose +0x10 count, +0x14 max, and +0x18 byte array record caught stars.
constexpr uint32_t RVA_TRACK_PROGRESS_CACHE_PTR = 0x002a7750;

// Controls whether unlock checks are active. 0 means everything is unlocked.
constexpr uint32_t RVA_UNLOCK_CHECKS_ENABLED = 0x0025c0f8;

// Car-specific force-unlock flag used by UpdateCarSelectability.
constexpr uint32_t RVA_FORCE_UNLOCK_ALL_CARS = 0x002fb64a;

// Native frontend unlock dialog trigger.
// -1 means no dialog; 0 means generic "new cars delivered" unlock message.
constexpr uint32_t RVA_TIER_UNLOCK_TRIGGER = 0x002630a0;

// Current Stunt Arena stars earned in the active profile.
constexpr uint32_t RVA_TOTAL_STARS_EARNED = 0x00b424f0;

// Maximum possible Stunt Arena stars for the active profile/content set.
constexpr uint32_t RVA_MAX_POSSIBLE_STARS = 0x00b42494;

constexpr uint32_t RVA_RACE_FINISHED_FLAG = 0x0a8ee7e0;

// Pointer globals used by in-race results and finish notifications.
constexpr uint32_t RVA_CURRENT_RACE_CLOCK_MS_PTR = 0x002a79d0;
constexpr uint32_t RVA_RACE_RESULT_TABLE_PTR = 0x002a7400;
// Native pointer to the primary local player's live car, used by race progress.
constexpr uint32_t RVA_LOCAL_PLAYER_CAR_PTR = 0x002a7440;
constexpr uint32_t RVA_PLAYER_COLORS_PTR = 0x002a6d90;

constexpr uint32_t RVA_SETTINGS_NCARS = 0x0aa8e930;
constexpr uint32_t RVA_NCARS = 0x00b43488;
constexpr uint32_t RVA_SETTINGS_NCARS_MENU_ITEM = 0x00264280;
constexpr uint32_t RVA_SETTINGS_LAPS_MENU_ITEM = 0x00264240;

// Native Game Settings menu item and panel descriptors under Options, copied as the Mod Settings template.
constexpr uint32_t RVA_OPTIONS_GAME_SETTINGS_MENU_ITEM = 0x00265460;
constexpr uint32_t RVA_OPTIONS_GAME_SETTINGS_MENU_PANEL = 0x002643a0;

// Native Next Track row descriptor, copied as the template for the Next Car selector.
constexpr uint32_t RVA_IN_RACE_NEXT_TRACK_ITEM = 0x002634c0;

// Native Resolution row descriptor in Video Settings; the descriptor is stored directly.
constexpr uint32_t RVA_VIDEO_RESOLUTION_ITEM = 0x00265120;

// Native Quit row descriptor, copied as the template for the Archipelago main-menu entry.
constexpr uint32_t RVA_MAIN_MENU_QUIT_ITEM = 0x00263600;

// Native Join Game IP input panel descriptor, copied as the Archipelago connection form template.
constexpr uint32_t RVA_JOIN_IP_MENU_PANEL = 0x00263a00;

// Current frontend menu action code. Values 2/3 are left/right.
constexpr uint32_t RVA_MENU_ACTION = 0x002637f4;

// Pointer to the active locale string table.
constexpr uint32_t RVA_LOCALE_STRINGS_PTR = 0x002a79a0;

// Pointer to frontend menu slot runtime storage.
constexpr uint32_t RVA_MENU_SLOTS_PTR = 0x002a6860;

// Native full car-selection panel.
constexpr uint32_t RVA_CAR_SELECTION_MENU_PANEL = 0x002658e0;

// Local player whose car is currently being selected (0..3).
constexpr uint32_t RVA_ACTIVE_PLAYER_SLOT = 0x0aaa0c84;

// Pointer-to-pointer to the active UI viewport transform. Native cup progress
// drawing reads *(*ptr + 0x10) and applies DAT_006755ec before subtracting 320.
constexpr uint32_t RVA_UI_VIEWPORT_PTR_PTR = 0x002a5f50;

// Native DrawCupStandingsTable horizontal coordinate scale (DAT_006755ec).
constexpr uint32_t RVA_CUP_PROGRESS_UI_COORD_SCALE = 0x002755ec;

// Pointer to the active post-race/menu display state. Native cup progress table is visible at state 4.
constexpr uint32_t RVA_POST_RACE_MENU_DISPLAY_STATE_PTR = 0x002a5da0;

constexpr uint32_t RVA_RACE_PARTICIPANT_COUNT = 0x00b3eb04;
constexpr uint32_t RVA_RACE_PARTICIPANT_RECORDS = 0x00b3eb50;

// Head of the active CarEntity linked list. Each node is a live car instance;
// this is separate from the CarInfo model metadata table.
constexpr uint32_t RVA_CAR_LIST_HEAD = 0x0a8ee9e8;

// Pointer to the active race settings block used by race setup.
constexpr uint32_t RVA_RACE_SETTINGS_PTR = 0x002a7910;

// Pointer to the active player/race info block populated by BuildGrid.
constexpr uint32_t RVA_PLAYER_RACE_INFO_PTR = 0x002a7770;

// Pointer to the global car-model half-scale flag copied by native BuildGrid
// into PlayerRaceInfo +0x34.
constexpr uint32_t RVA_DRINKME_ENABLED_PTR = 0x002a5e50;

// Pointer variable holding the active CupProfile during a championship.
constexpr uint32_t RVA_ACTIVE_CUP_PTR = 0x0025ec60;

// Native championship runtime state.
constexpr uint32_t RVA_CURRENT_CUP_INDEX = 0x002fbbe0;
constexpr uint32_t RVA_CURRENT_CUP_STAGE_INDEX = 0x002fbbe4;
constexpr uint32_t RVA_CUP_TRIES_LEFT = 0x002fbbe8;
constexpr uint32_t RVA_CUP_STAGE_DIRECTION = 0x002fbbec;
constexpr uint32_t RVA_CUP_POST_RACE_STATE = 0x002fbbd0;
constexpr uint32_t RVA_CUP_RESULT = 0x002fce70;
constexpr uint32_t RVA_NATIVE_CUP_PARTICIPANTS = 0x002fbbf0;
constexpr uint32_t RVA_NATIVE_CUP_STANDINGS_SORTED = 0x002fc530;

// Pointer globals used when returning from a completed cup to the frontend.
constexpr uint32_t RVA_FRONTEND_CUP_RESULT_FLAG_PTR = 0x002a7470;
constexpr uint32_t RVA_GAME_STATE_FUNCTION_PTR = 0x002a62c0;
constexpr uint32_t RVA_MENU_INITIALIZE_FRONTEND_PTR = 0x002a47f0;





// ----------------------------------------------------------------------------
// Call sites
// ----------------------------------------------------------------------------

// Return address after F11 calls ApplyWindowMode inside ProcessSDLEvents.
// Distinguishes a user mode change from temporary fullscreen changes for dialogs.
constexpr uint32_t RVA_F11_APPLY_MODE_RETURN = 0x00002bfa;

// Return address after ProcessSDLEvents automatically calls SDL_MinimizeWindow.
// Distinguishes focus-loss minimization from other callers of the SDL function.
constexpr uint32_t RVA_FOCUS_LOSS_MINIMIZE_RETURN = 0x00002e1d;

// ----------------------------------------------------------------------------
// AbsFromRva
//
// Converts a compile-time RVA constant to the actual runtime address by
// adding the base address RVGL was loaded at. Call this at hook installation
// time — not at compile time — because the module base is only known once
// the process is running.
// ----------------------------------------------------------------------------
#if !defined(RVGL_RANDOMIZER_USE_PLATFORM_ADDRESS_RESOLVER)
inline uintptr_t AbsFromRva(uint32_t rva) {
    return reinterpret_cast<uintptr_t>(GetModuleHandleA("rvgl.exe")) + rva;
}
#endif
