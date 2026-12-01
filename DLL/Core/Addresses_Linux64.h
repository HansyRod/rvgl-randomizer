#pragma once
#include <cstdint>

// ============================================================================
// Addresses_Linux64.h
//
// RVA constants for all hooked and read functions/globals in Linux RVGL 64-bit.
// These are relative virtual addresses: offsets from the start of rvgl.64.
//
// To update after an RVGL update:
//   1. Open the new rvgl.64 in Ghidra.
//   2. Find each function listed below.
//   3. Replace the constant with the new RVA (address shown in Ghidra
//      minus the image base, which is 0x00400000 for this RVGL import).
// ============================================================================

// ----------------------------------------------------------------------------
// Functions
// ----------------------------------------------------------------------------

// MainGameLoop(int argc, char** argv) and its per-frame SDL event pump.
constexpr uint32_t RVA_MAIN_GAME_LOOP = 0x0000a960;
constexpr uint32_t RVA_PROCESS_SDL_EVENTS = 0x0000d8f0;

// Window mode: native SDL transitions, Video Settings, and layout refresh.
// ApplyWindowMode - applies the fullscreen flag and selected native display mode.
constexpr uint32_t RVA_APPLY_WINDOW_MODE = 0x0012f120;

// RefreshWindowLayout - reads window/drawable dimensions and updates cameras and menus.
constexpr uint32_t RVA_REFRESH_WINDOW_LAYOUT = 0x0012ef30;

// BuildVideoSettingsMenu - registers the native Video Settings rows.
constexpr uint32_t RVA_BUILD_VIDEO_SETTINGS_MENU = 0x00148450;

// DrawMenuRow - draws a localized label for a native menu row.
constexpr uint32_t RVA_DRAW_MENU_ROW = 0x0013bd90;

// Normal game-state loops, entered after content loading has completed.
constexpr uint32_t RVA_MENU_UPDATE_LOOP = 0x00138c50;
constexpr uint32_t RVA_IN_RACE_GAME_LOOP = 0x00061b70;

// Pause/results menu and the native fade-out/restart request.
constexpr uint32_t RVA_BUILD_IN_RACE_MENU = 0x00137f30;
constexpr uint32_t RVA_HANDLE_IN_RACE_MENU_ACTION = 0x00137cc0;
constexpr uint32_t RVA_SET_RACE_STATE = 0x0008ec80;

// LoadVanillaCarPool - loads the built-in car pool into memory.
constexpr uint32_t RVA_LOAD_VANILLA_CAR_POOL   = 0x00047350;

// LoadCustomCarPool - loads the custom car pool into memory.
constexpr uint32_t RVA_LOAD_CUSTOM_CAR_POOL = 0x00047d20;

// DirScan_Next / DirScan_Open - VFS directory scan helpers.
constexpr uint32_t RVA_DIR_SCAN_NEXT = 0x0012cfd0;
constexpr uint32_t RVA_DIR_SCAN_OPEN = 0x0012ce80;

// CreateCarbox - sets up the frontend textures for car selection.
constexpr uint32_t RVA_CREATE_CARBOX = 0x0014afc0;

// LoadTextureByName - receives a file path and loads a texture to a given slot id.
constexpr uint32_t RVA_LOAD_TEXTURE_BY_NAME = 0x00099550;

// SyncCarInfoFromPhysics - Runs when a car instance is initialized,
// copies parameters back from physics object into CarInfo.
constexpr uint32_t RVA_SYNC_CAR_INFO_FROM_PHYSICS = 0x00044820;

// ParseParametersTxt - Parses the basic metadata when loading a car.
constexpr uint32_t RVA_PARSE_PARAMETERS_TXT = 0x00043f70;

// LoadVanillaTracks - loads the vanilla tracks into memory using the default folder paths.
constexpr uint32_t RVA_LOAD_VANILLA_TRACKS = 0x0005a030;

// LoadCustomTracks - scans the game folders and loads the custom tracks into memory.
constexpr uint32_t RVA_LOAD_CUSTOM_TRACKS = 0x0005a100;

// UpdateLevelMusic - selects the current level's custom music or Redbook track.
constexpr uint32_t RVA_UPDATE_LEVEL_MUSIC = 0x000667e0;

// LoadDefaultCups - loads the vanilla cups into memory using the default folder paths.
constexpr uint32_t RVA_LOAD_VANILLA_CUPS = 0x00052fd0;

// LoadCustomCups - scans the game folders and loads the custom cups into memory.
constexpr uint32_t RVA_LOAD_CUSTOM_CUPS = 0x00053040;

// Cup_InitializeAndValidateAll - validates and updates unlock state for all cups.
constexpr uint32_t RVA_CUP_INITIALIZE_AND_VALIDATE_ALL = 0x00053400;

// Cup_ValidateAndCheckUnlock - validates one cup and updates its isUnlocked flag.
constexpr uint32_t RVA_CUP_VALIDATE_AND_CHECK_UNLOCK = 0x000500a0;

// UpdateCarSelectability - Based on the obtainCondition of each car,
// manipulates the "selectableByPlayer" flag.
constexpr uint32_t RVA_UPDATE_CAR_SELECTABILITY = 0x00044310;

// GetProfileIndex - Returns the index of the profile by name.
constexpr uint32_t RVA_GET_PROFILE_INDEX = 0x0007ae30;

// Profile_CreateOrLoad - Creates or loads a profile by display name.
constexpr uint32_t RVA_PROFILE_CREATE_OR_LOAD = 0x0007ba60;

// Profile_LoadAndReset - Loads a profile and resets state.
constexpr uint32_t RVA_PROFILE_LOAD_AND_RESET = 0x0007b910;

// LoadSettingsFromIni - Loads the INI file and stores settings in global variables in memory.
constexpr uint32_t RVA_LOAD_SETTINGS_FROM_INI = 0x00080a70;

// Ini_SaveProfile - saves the base-game profile INI file.
constexpr uint32_t RVA_INI_SAVE_PROFILE = 0x00081e70;

// VFS_ResolvePath - resolves a VFS-relative path to the active install path.
constexpr uint32_t RVA_VFS_RESOLVE_PATH = 0x0012b590;

// Track_ApplyCustomUnlock - Update a track's unlock status based on its obtain condition and the player's profile.
constexpr uint32_t RVA_TRACK_APPLY_CUSTOM_UNLOCK = 0x0005b870;

// Track_FileExists - returns true when the track's .inf exists in the VFS.
constexpr uint32_t RVA_TRACK_FILE_EXISTS = 0x0005b620;

// Track_ReversedDirExists - returns true when levels/<folder>/reversed exists.
constexpr uint32_t RVA_TRACK_REVERSED_DIR_EXISTS = 0x0005a4e0;

// CheckIfTierChampionshipWon - returns true if championship for given difficulty has been beaten
constexpr uint32_t RVA_CHECK_IF_TIER_CHAMPIONSHIP_WON = 0x00051980;

// CheckIfTierTimeTrialsBeaten - returns true if normal time trial for all tracks in the given difficulty has been beaten
constexpr uint32_t RVA_CHECK_IF_TIER_TIME_TRIALS_BEATEN = 0x00051700;

// CheckIfTierPracticeStarsFound - returns true if practice stars for all tracks in the given difficulty have been found
constexpr uint32_t RVA_CHECK_IF_TIER_PRACTICE_STARS_FOUND = 0x00051880;

// checkIfTierSingleRacesWon - returns true if single races for all tracks in the given difficulty have been won
constexpr uint32_t RVA_CHECK_IF_TIER_SINGLE_RACES_WON = 0x00051900;

// InitCarPhysicsBlock - Initializes the physics object for a car
constexpr uint32_t RVA_INIT_CAR_PHYSICS_BLOCK = 0x00044a70;

// Token_Matches - String comparison function used when reading from parameters file
constexpr uint32_t RVA_TOKEN_MATCHES = 0x0012a720;

// ReadTokenFloat - Reads a float value from a file
constexpr uint32_t RVA_READ_TOKEN_FLOAT = 0x0012aec0;

// ReadTokenInt - Reads an integer value from a file
constexpr uint32_t RVA_READ_TOKEN_INT = 0x0012b030;

// ReadTokenBool - Reads a boolean value from a file
constexpr uint32_t RVA_READ_TOKEN_BOOL = 0x0012aba0;

// DrawPostRaceLeaderboard - Draws the results table after finishing a race.
constexpr uint32_t RVA_DRAW_POST_RACE_LEADERBOARD = 0x00067da0;

// UpdateTimeTrialLeaderboards - saves time trial leaderboard entries and sets
// challenge progress flags when challenge times are beaten.
constexpr uint32_t RVA_UPDATE_TIME_TRIAL_LEADERBOARDS = 0x0007be50;

// Pickup_CollectProgressObject - handles collectible pickup effects and sets
// practice / Stunt Arena progress.
constexpr uint32_t RVA_PICKUP_COLLECT_PROGRESS_OBJECT = 0x000ca3c0;

// Engine_UpdateRaceProgress - updates lap/race state and sets single-race win progress.
constexpr uint32_t RVA_ENGINE_UPDATE_RACE_PROGRESS = 0x0011cc60;

// Cup_OnStageFinished - handles final cup result and sets championship progress.
constexpr uint32_t RVA_CUP_ON_STAGE_FINISHED = 0x00052d20;

// Cup_GenerateOpponentGrid - builds the persistent championship participant table.
constexpr uint32_t RVA_CUP_GENERATE_OPPONENT_GRID = 0x00050be0;

// BuildGrid - prepares the next championship race and adds its participants.
constexpr uint32_t RVA_BUILD_GRID = 0x00051570;

// UpdateCupPostRaceProgress - championship post-race points/standings state machine.
constexpr uint32_t RVA_UPDATE_CUP_POST_RACE_PROGRESS = 0x00051b10;

// DrawCupStandingsTable - draws the championship post-race standings table.
constexpr uint32_t RVA_DRAW_CUP_STANDINGS_TABLE = 0x00066bb0;

// ResetCurrentTrackSelectionState - clears the active track folder and participant counters.
constexpr uint32_t RVA_RESET_CURRENT_TRACK_SELECTION_STATE = 0x000567f0;

// Race_TeardownAndSave - tears down the active race and saves progress/session output.
constexpr uint32_t RVA_RACE_TEARDOWN_AND_SAVE = 0x0005d350;

// Level_DestroyAndFree - destroys and frees the loaded level.
constexpr uint32_t RVA_LEVEL_DESTROY_AND_FREE = 0x0005ced0;

// Loads the next race from PlayerRaceInfo after cup stage transitions.
constexpr uint32_t RVA_LOAD_NEXT_RACE_FROM_PLAYER_RACE_INFO = 0x0000ff70;

// DrawProgressTable - draws the frontend profile progress table panel.
constexpr uint32_t RVA_DRAW_PROGRESS_TABLE = 0x00148b70;

// DrawPreRaceSummary - draws the summary panel shown before a race.
constexpr uint32_t RVA_DRAW_PRE_RACE_SUMMARY = 0x00149840;

// CarSelectionHandler - draws the selected car's name and statistics.
constexpr uint32_t RVA_CAR_SELECTION_HANDLER = 0x0014c890;

// Start-race frontend menu builder and action handler.
constexpr uint32_t RVA_BUILD_START_RACE_MENU = 0x00151a00;
constexpr uint32_t RVA_HANDLE_START_RACE_MENU_ACTION = 0x00151af0;

// BuildMainMenu / HandleMainMenuAction - main-menu hooks.
constexpr uint32_t RVA_BUILD_MAIN_MENU = 0x001396b0;
constexpr uint32_t RVA_HANDLE_MAIN_MENU_ACTION = 0x001395e0;

// ActivateMenuDisplaySlot - starts a frontend display slot's transition to another panel.
constexpr uint32_t RVA_ACTIVATE_MENU_DISPLAY_SLOT = 0x00139ba0;

// Input_GetTextInput - returns pending UTF-8 text or editing commands from the native input system.
constexpr uint32_t RVA_INPUT_GET_TEXT_INPUT = 0x00121860;

// Linux rvgl.64 does not call SDL_MinimizeWindow on focus loss; kept as 0 for parity.
constexpr uint32_t RVA_SDL_MINIMIZE_WINDOW = 0;

// Options frontend menu builder and action handler.
constexpr uint32_t RVA_BUILD_OPTIONS_MENU = 0x00148a90;
constexpr uint32_t RVA_HANDLE_OPTIONS_MENU_ACTION = 0x00148a10;

// Game Settings builder, shared by frontend and in-race Options.
constexpr uint32_t RVA_BUILD_GAME_SETTINGS_MENU = 0x001452f0;

// Registers one MenuItemDescriptor in the currently active frontend menu slot.
constexpr uint32_t RVA_REGISTER_MENU_ITEM_IN_ACTIVE_MENU = 0x0013a110;

// Shared frontend menu action handler for up/down/left/right/back navigation.
constexpr uint32_t RVA_HANDLE_GENERIC_MENU_ACTION = 0x0013ba30;

// RegisterFinishTime - adds a car to the 30-entry race result table.
constexpr uint32_t RVA_REGISTER_FINISH_TIME = 0x000eb080;

// SetCarBehaviourState - switches a live car entity between native behavior states.
constexpr uint32_t RVA_SET_CAR_BEHAVIOUR_STATE = 0x000ea540;

// UI_SetPostRacePopup - shows the bottom-center race finish notification.
constexpr uint32_t RVA_UI_SET_POST_RACE_POPUP = 0x0006f040;

// Track_LoadProgressFromFile - loads one track's profile progress flags.
constexpr uint32_t RVA_TRACK_LOAD_PROGRESS_FROM_FILE = 0x0007b340;

constexpr uint32_t RVA_RACE_SESSION_SETUP = 0x00057a30;
constexpr uint32_t RVA_SETUP_ALL_RACE_CARS = 0x00056c10;
constexpr uint32_t RVA_RANDOMIZE_CAR_PICKS = 0x00056f40;
constexpr uint32_t RVA_ASSIGN_START_POSITIONS = 0x00056dc0;
constexpr uint32_t RVA_ADD_PARTICIPANT_AND_COUNT = 0x00056690;
constexpr uint32_t RVA_UPDATE_RACE_POSITIONS = 0x00010970;

constexpr uint32_t RVA_CREATE_CAR_ENTITY       = 0x000eab40;
constexpr uint32_t RVA_COMPUTE_SPAWN_ORIENT    = 0x000a93a0;
constexpr uint32_t RVA_SET_CAR_TRANSFORM       = 0x000aa3a0;
constexpr uint32_t RVA_GET_COLLISION_GRID_CELL_INDEX = 0x00112090;
constexpr uint32_t RVA_TRACE_SEGMENT_COLLISION_GRID = 0x001161d0;
// Checks a query point against every waypoint-associated race-route OBB.
constexpr uint32_t RVA_FIND_TRACK_ZONE_FOR_CAR_BRUTE_FORCE = 0x00019730;

// Runtime route-section graph loaded from the current track's .pan file.
constexpr uint32_t RVA_ROUTE_SECTION_COUNT = 0x002cdac8;
constexpr uint32_t RVA_ROUTE_SECTIONS = 0x002cdad0;

constexpr uint32_t RVA_LOAD_OBJECTS_FROM_FOB = 0x000e6bb0;
constexpr uint32_t RVA_CREATE_OBJECT_FROM_FOB = 0x000e69e0;

// Numeric value menu controls
constexpr uint32_t RVA_DRAW_NUMERIC_MENU_VALUE = 0x00140ef0;
constexpr uint32_t RVA_DECREMENT_NUMERIC_MENU_VALUE = 0x0013bd40;
constexpr uint32_t RVA_INCREMENT_NUMERIC_MENU_VALUE = 0x0013bcf0;

// Render functions
constexpr uint32_t RVA_DRAW_UI_TEXT = 0x00095aa0;
constexpr uint32_t RVA_DRAW_SPRITE_2D = 0x00069cb0;
constexpr uint32_t RVA_UI_DRAW_ROUNDED_RECT = 0x0013d350;
constexpr uint32_t RVA_SETUP_GL_RENDER_STATE = 0x000958e0;
constexpr uint32_t RVA_FLUSH_DEFERRED_UI_BATCHES = 0x00088b00;

// Shared menu/race fade and UI rendering step, after graphics initialization.
constexpr uint32_t RVA_UPDATE_RACE_STATE = 0x0008ecf0;

// Loading screens present directly, without calling UpdateRaceState.
constexpr uint32_t RVA_SCREENSHOT_AND_FRAME_END = 0x0012f4c0;

// Checks whether a track should be selectable/visible in the current frontend mode.
constexpr uint32_t RVA_TRACK_IS_AVAILABLE_FOR_FRONTEND = 0x0005c520;

// Counts visible UTF-8 characters while ignoring combining marks.
constexpr uint32_t RVA_UTF8_VISIBLE_CHAR_COUNT = 0x0012a3d0;

// String_LastCharPos - returns a byte offset at a native display-character boundary.
constexpr uint32_t RVA_STRING_LAST_CHAR_POS = 0x0012a250;

// u8_check - PLT stub for libunistring's UTF-8 validator.
constexpr uint32_t RVA_UTF8_CHECK = 0x00007ec0;


// ----------------------------------------------------------------------------
// Globals
// ----------------------------------------------------------------------------

// Native fullscreen byte; 1 includes both exclusive and desktop fullscreen.
constexpr uint32_t RVA_FULLSCREEN_FLAG = 0x002c2bc0;

// Native -nores byte; 1 selects desktop fullscreen without a resolution change.
constexpr uint32_t RVA_NORES_FLAG = 0x002cd416;

// SDL_Window pointer variable. Dereference once to obtain the opaque window handle.
constexpr uint32_t RVA_SDL_WINDOW = 0x0aa711f0;

// SDL_mutex pointer variable. Dereference once for loading/render synchronization.
constexpr uint32_t RVA_RENDER_MUTEX = 0x002cd078;

// Native byte set while window layout is updated under the render mutex.
constexpr uint32_t RVA_RENDER_UPDATING_FLAG = 0x002cd070;

// Native loading-thread service callback. LevelLoad sets this while drawing
// loading frames and clears it before returning to normal menu/race rendering.
constexpr uint32_t RVA_LOADING_FRAME_CALLBACK = 0x002cd080;

// Pointer to the CarInfo array.
// Dereference to get the base address of the car pool.
constexpr uint32_t RVA_CAR_TABLE   = 0x002e4ad0;

// Number of cars currently in the pool.
// Includes both vanilla (49) and any loaded custom cars.
constexpr uint32_t RVA_CAR_COUNT   = 0x002e4ad8;

// Pointer table of 49 "cars/<name>" path strings used by LoadVanillaCarPool.
// Each entry points to a null-terminated string in .rodata.
// Override pointers before LoadVanillaCarPool to replace base cars.
constexpr uint32_t RVA_VANILLA_CAR_PATHS = 0x00233c40;

// Pointer to g_VanillaTrackArray.
constexpr uint32_t RVA_VANILLA_TRACKS_TABLE   = 0x002c6960;

// Pointer to g_CustomTrackArray.
constexpr uint32_t RVA_CUSTOM_TRACKS_TABLE   = 0x00b29920;

// Number of tracks currently in the track pool.
// Includes both vanilla (21) and custom tracks.
constexpr uint32_t RVA_TRACK_COUNT   = 0x002cd4b0;

// Pointer to the CupProfile array - with DC data.
// Index 0 is the Bronze Cup, index 1 is the Silver Cup, etc.
constexpr uint32_t RVA_DC_CUP_ARRAY = 0x002c57e0;

// Pointer to the CupProfile array - with vanilla (non-DC) data.
// First entry of the array is empty, index 1 is the Bronze Cup, etc.
constexpr uint32_t RVA_VANILLA_CUP_ARRAY = 0x002c5fe0;

// Global variable for CupDC setting. If enabled, DC Cups are used and DC Cars can be loaded into championships.
constexpr uint32_t RVA_CUP_DC = 0x00b2e41e;

// Global setting that enables or disables random skins.
constexpr uint32_t RVA_RANDOM_SKINS_ENABLED = 0x00b2e422;

// Number of loaded custom cup profiles.
constexpr uint32_t RVA_CUSTOM_CUPS_COUNT = 0x002e5b40;

// Pointer to the dynamically allocated custom cup profile array.
constexpr uint32_t RVA_CUSTOM_CUP_ARRAY = 0x002e5b48;

// Global variable for the current game mode
constexpr uint32_t RVA_GAME_MODE = 0x002cd4a0;

// Direct race-transition request integer (resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_RACE_TRANSITION_REQUEST_PTR = 0x00b29b14;

// Direct replay-playback flag (resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_REPLAY_PLAYBACK_FLAG_PTR = 0x00b2e226;

// Linux direct active profile progress cache block. Name kept for parity with
// Windows, where this constant points to a pointer variable. Do not
// double-dereference this address on Linux. Fields match the Windows pointed-to
// block: +0x10 count, +0x14 max, +0x18 byte array record caught stars.
constexpr uint32_t RVA_TRACK_PROGRESS_CACHE_PTR = 0x00b2d460;

// Controls whether unlock checks are active. 0 means everything is unlocked.
constexpr uint32_t RVA_UNLOCK_CHECKS_ENABLED = 0x002c2c98;

// Car-specific force-unlock flag used by UpdateCarSelectability.
constexpr uint32_t RVA_FORCE_UNLOCK_ALL_CARS = 0x002e55ba;

// Native frontend unlock dialog trigger.
// -1 means no dialog; 0 means generic "new cars delivered" unlock message.
constexpr uint32_t RVA_TIER_UNLOCK_TRIGGER = 0x002c9b80;

// Current Stunt Arena stars earned in the active profile.
constexpr uint32_t RVA_TOTAL_STARS_EARNED = 0x00b2d410;

// Maximum possible Stunt Arena stars for the active profile/content set.
constexpr uint32_t RVA_MAX_POSSIBLE_STARS = 0x00b2d414;

// Native race-finished flag (g_RaceFinishedFlag).
constexpr uint32_t RVA_RACE_FINISHED_FLAG = 0x0a8d9c00;

// Direct globals on Linux (resolved via RVGL::ResolveGlobalPtr for parity with Windows .refptr slots).
constexpr uint32_t RVA_CURRENT_RACE_CLOCK_MS_PTR = 0x0aa341b4;
constexpr uint32_t RVA_RACE_RESULT_TABLE_PTR = 0x0a8d9c20;
constexpr uint32_t RVA_LOCAL_PLAYER_CAR_PTR = 0x0a8d9e20;
constexpr uint32_t RVA_PLAYER_COLORS_PTR = 0x002c7360;

constexpr uint32_t RVA_SETTINGS_NCARS = 0x0aa79d10;
constexpr uint32_t RVA_NCARS = 0x00b2e408;
constexpr uint32_t RVA_SETTINGS_NCARS_MENU_ITEM = 0x002cad60;
constexpr uint32_t RVA_SETTINGS_LAPS_MENU_ITEM = 0x002cad20;

// Native Game Settings menu item and panel descriptors under Options, copied as the Mod Settings template.
constexpr uint32_t RVA_OPTIONS_GAME_SETTINGS_MENU_ITEM = 0x002cbf40;
constexpr uint32_t RVA_OPTIONS_GAME_SETTINGS_MENU_PANEL = 0x002cae80;

// Native Next Track row descriptor, copied as the template for the Next Car selector.
constexpr uint32_t RVA_IN_RACE_NEXT_TRACK_ITEM = 0x002c9fa0;

// Native Resolution row descriptor in Video Settings; the descriptor is stored directly.
constexpr uint32_t RVA_VIDEO_RESOLUTION_ITEM = 0x002cbc00;

// Native Quit row descriptor, copied as the template for the Archipelago main-menu entry.
constexpr uint32_t RVA_MAIN_MENU_QUIT_ITEM = 0x002ca0c0;

// Native Join Game IP input panel descriptor, copied as the Archipelago connection form template.
constexpr uint32_t RVA_JOIN_IP_MENU_PANEL = 0x002ca4e0;

// Current frontend menu action code. Values 2/3 are left/right.
constexpr uint32_t RVA_MENU_ACTION = 0x002ca2b4;

// Direct active locale string table (char*[617], resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_LOCALE_STRINGS_PTR = 0x0aa7a3c0;

// Direct frontend menu slot runtime storage (MenuPanelSlot[2], resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_MENU_SLOTS_PTR = 0x0aa79de0;

// Native full car-selection panel.
constexpr uint32_t RVA_CAR_SELECTION_MENU_PANEL = 0x002cc3c0;

// Local player whose car is currently being selected (0..3).
constexpr uint32_t RVA_ACTIVE_PLAYER_SLOT = 0x0aa8c024;

// Pointer to the active UI viewport transform (single indirection on Linux, resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_UI_VIEWPORT_PTR_PTR = 0x002c8338;

// Native DrawCupStandingsTable horizontal coordinate scale (0.5f).
constexpr uint32_t RVA_CUP_PROGRESS_UI_COORD_SCALE = 0x0022d540;

// Direct post-race/menu display state (resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_POST_RACE_MENU_DISPLAY_STATE_PTR = 0x002e5b50;

constexpr uint32_t RVA_RACE_PARTICIPANT_COUNT = 0x00b28a84;
constexpr uint32_t RVA_RACE_PARTICIPANT_RECORDS = 0x00b28ad0;

// Head of the active CarEntity linked list. Each node is a live car instance;
// this is separate from the CarInfo model metadata table.
constexpr uint32_t RVA_CAR_LIST_HEAD = 0x0a8d9e08;

// Direct active race settings block (RaceSettingsRuntime, resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_RACE_SETTINGS_PTR = 0x0aa79d00;

// Direct active player/race info block (PlayerRaceInfoRuntime, resolved via RVGL::ResolveGlobalPtr).
constexpr uint32_t RVA_PLAYER_RACE_INFO_PTR = 0x00b28a80;

// Direct car-model half-scale flag copied by native BuildGrid into PlayerRaceInfo +0x34.
constexpr uint32_t RVA_DRINKME_ENABLED_PTR = 0x002e55b5;

// Pointer variable holding the active CupProfile during a championship.
constexpr uint32_t RVA_ACTIVE_CUP_PTR = 0x002c57a0;

// Native championship runtime state.
constexpr uint32_t RVA_CURRENT_CUP_INDEX = 0x002e5b60;
constexpr uint32_t RVA_CURRENT_CUP_STAGE_INDEX = 0x002e5b64;
constexpr uint32_t RVA_CUP_TRIES_LEFT = 0x002e5b68;
constexpr uint32_t RVA_CUP_STAGE_DIRECTION = 0x002e5b6c;
constexpr uint32_t RVA_CUP_POST_RACE_STATE = 0x002e5b50;
constexpr uint32_t RVA_CUP_RESULT = 0x002e6df0;
constexpr uint32_t RVA_NATIVE_CUP_PARTICIPANTS = 0x002e5b70;
constexpr uint32_t RVA_NATIVE_CUP_STANDINGS_SORTED = 0x002e64b0;

// Direct globals/functions used when returning from a completed cup to the frontend.
constexpr uint32_t RVA_FRONTEND_CUP_RESULT_FLAG_PTR = 0x0aa79c88;
constexpr uint32_t RVA_GAME_STATE_FUNCTION_PTR = 0x002cd088;
constexpr uint32_t RVA_MENU_INITIALIZE_FRONTEND_PTR = 0x001387b0;


// ----------------------------------------------------------------------------
// Call sites
// ----------------------------------------------------------------------------

// Return address after F11 calls ApplyWindowMode inside ProcessSDLEvents.
constexpr uint32_t RVA_F11_APPLY_MODE_RETURN = 0x0000db7a;

// Unused on Linux because ProcessSDLEvents does not call SDL_MinimizeWindow on focus loss.
constexpr uint32_t RVA_FOCUS_LOSS_MINIMIZE_RETURN = 0;


// ----------------------------------------------------------------------------
// AbsFromRva
//
// Converts a compile-time RVA constant to the actual runtime address by
// adding the base address RVGL was loaded at. Call this at hook installation
// time, not at compile time, because the module base is only known once
// the process is running.
// ----------------------------------------------------------------------------
