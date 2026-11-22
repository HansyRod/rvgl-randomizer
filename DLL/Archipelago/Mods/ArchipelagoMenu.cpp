#include "ArchipelagoMenu.h"
#include "ArchipelagoClient.h"
#include "ArchipelagoLog.h"
#include "RVGLAddresses.h"
#include "CarHooks.h"
#include "LocaleUtils.h"
#include "Platform.h"
#include "RandomizerState.h"
#include "RVGLMenuStructs.h"
#include "RVGLMemory.h"
#include "SDLFunctions.h"
#include <algorithm>

namespace Randomizer {

FnBuildMenu Orig_BuildMainMenu = nullptr;
FnHandleMenuAction Orig_HandleMainMenuAction = nullptr;

namespace {

constexpr int kTitleLabel = 0x23;
constexpr int kSelectProfileLabel = 0x211;
constexpr int kConfirm = 5;
constexpr int kCancel = 4;
constexpr int kCtrlModifiers = 0xc0; // SDL KMOD_LCTRL | KMOD_RCTRL.
constexpr int kVScancode = 25;

MenuItemDescriptor g_archipelagoMainMenuItem{};
MenuItemDescriptor* g_startRaceMainMenuItem = nullptr;
MenuItemDescriptor g_connectionMenuItems[4]{};
alignas(8) MenuPanelDescriptor g_connectionMenuPanel{};
bool g_connectionMenuInitialized = false;
bool g_closeMenuAfterConnection = false;
std::string g_serverUrlInput;
std::string g_passwordInput;
bool g_pasteShortcutHeld = false;

// Native menu labels are locale-table indices. Borrow unused-in-this-menu
// entries and restore them when leaving, including after a language reload.
// The original entries are Laps, Length, Bronze Cup, Silver Cup and Gold Cup.
LocaleStringOverride g_menuLocaleOverrides[] = {
    {kTitleLabel, "Archipelago"},
    {kTitleLabel + 1, "Slot Name"},
    {kTitleLabel + 2, "Server URL"},
    {kTitleLabel + 3, "Password"},
    {kTitleLabel + 4, "Connect"}
};

MenuPanelDescriptor* ActivePanel(int slotIndex) {
    auto* slot = GetMenuPanelSlot(slotIndex);
    return slot == nullptr ? nullptr : slot->panel;
}

bool HasArchipelagoMetadata() {
    const auto* config = GetActiveConfig();
    return config != nullptr && config->archipelago.has_value();
}

void UpdateStartRaceMenuState(int slotIndex) {
    if (g_startRaceMainMenuItem == nullptr) {
        return;
    }
    const auto* cars = GetCarPool();
    const int carCount = GetRuntimeCarCount();
    // Match native car selection, including cars that failed to load.
    // Cached AP items already restore availability for later offline launches.
    const bool available = cars != nullptr && carCount > 0 &&
        std::any_of(cars, cars + carCount,
            [](const CarInfo& car) { return car.selectableByPlayer && !car.isInvalid; });
    g_startRaceMainMenuItem->flags.selectable = available;
    g_startRaceMainMenuItem->flags.enabled = available;
    // Native menu builds clamp the selection but do not skip disabled rows.
    // Start Race is always first; only move selection when that menu is displayed.
    auto* slot = GetMenuPanelSlot(slotIndex);
    if (!available && slot != nullptr && slot->panel != nullptr && slot->itemCount > 0 &&
        slot->items[0] == g_startRaceMainMenuItem && slot->panel->selectedItem == 0) {
        RVGL_HandleGenericMenuAction(slotIndex, 1);
    }
}

bool IsValidInput(const std::string& text, size_t limit) {
    // Reject the whole edit, rather than truncating a password or a pasted address.
    // Use the game's Unicode library; only the length and single-line policy are ours.
    return text.size() <= limit && RVGL_UTF8Check(text.c_str(), text.size()) == nullptr &&
        std::none_of(text.begin(), text.end(), [](unsigned char c) { return c < 0x20 || c == 0x7f; });
}

void ReadInput(int slotIndex, int itemIndex) {
    auto* slot = GetMenuPanelSlot(slotIndex);
    // RenderMenuPanel invokes every value callback, including outgoing panels.
    // Only the selected field of the foreground, settled panel may consume text.
    // Match native HandleMenuRowInput: a secondary menu blocks primary-menu input.
    if (slotIndex != 0 ||                                     // Input is handled only in the primary menu slot.
        slot == nullptr ||                                   // The menu slot must exist before reading its fields.
        slot->panel != &g_connectionMenuPanel ||              // The displayed panel must be our connection menu.
        slot->nextPanel != &g_connectionMenuPanel ||          // Ignore input while leaving for another menu.
        slot->state != 1 ||                                  // Wait until the panel's opening transition has finished.
        g_connectionMenuPanel.selectedItem != itemIndex ||    // Only the selected field may process input.
        IsArchipelagoConnectionPending() ||                  // Keep fields locked during connection attempts/retries.
        (ActivePanel(1) != nullptr)) {                        // A secondary menu takes input priority over this one.
        return;
    }

    // Select the focused field's buffer and its maximum length in UTF-8 bytes.
    std::string& value = itemIndex == 1 ? g_serverUrlInput : g_passwordInput;
    const size_t limit = itemIndex == 1 ? 1023 : 255;

    // Detect Ctrl+V using SDL's modifier flags and keyboard scancode states.
    const bool control = (RVGL_SDLGetModState() & kCtrlModifiers) != 0;
    int keyCount = 0;
    const uint8_t* keys = RVGL_SDLGetKeyboardState(&keyCount);
    const bool paste = control && keys != nullptr && keyCount > kVScancode && keys[kVScancode] != 0;
    // Paste once per press, rather than on every frame while Ctrl+V is held.
    if (paste && !g_pasteShortcutHeld) {
        char* text = RVGL_SDLGetClipboardText();
        if (text != nullptr) {
            // Replace the entire field with the validated clipboard text.
            if (IsValidInput(text, limit)) {
                value = text;
            } else {
                LogArchipelagoMessage("Paste rejected: use one line within the input length limit.");
            }
            // SDL owns the clipboard allocation, so use its matching free function.
            RVGL_SDLFree(text);
        }
    }
    g_pasteShortcutHeld = paste;
    // Do not append text generated by Ctrl shortcuts to the field.
    if (control) {
        return;
    }

    // Read native text or editing commands, with key repeat enabled.
    const char* input = RVGL_InputGetTextInput(true);
    if (input == nullptr || *input == '\0') {
        return;
    }
    if (*input == '\b') {
        // Remove one native display character, including its combining accents.
        value.resize(static_cast<size_t>(RVGL_StringLastCharPos(value.c_str(), -1)));
    } else if (static_cast<unsigned char>(*input) == 0x7f) {
        // Delete clears the entire field.
        value.clear();
    } else if (static_cast<unsigned char>(*input) >= 0x20) {
        // Append printable input only if the complete value passes validation.
        const std::string replacement = value + input;
        if (IsValidInput(replacement, limit)) {
            value = replacement;
        }
    }
}

void DrawFormValue(int slotIndex, int itemIndex) {
    auto* slot = GetMenuPanelSlot(slotIndex);
    if (slot == nullptr) {
        return;
    }
    if (itemIndex == 1 || itemIndex == 2) {
        ReadInput(slotIndex, itemIndex);
    }
    std::string value;
    if (itemIndex == 0) {
        const auto* config = GetActiveConfig();
        if (config != nullptr && config->archipelago.has_value()) {
            value = config->archipelago->slotName;
        }
    } else if (itemIndex == 1) {
        value = g_serverUrlInput;
    } else {
        const auto count = RVGL_UTF8GetVisibleCharCount(const_cast<char*>(g_passwordInput.c_str()));
        value.assign(static_cast<size_t>(count), '*');
    }
    // Keep the end visible while typing, preserving native display-character boundaries.
    // This affects drawing only; the complete address/password is retained.
    if (RVGL_UTF8GetVisibleCharCount(value.data()) > 31) {
        value.erase(0, static_cast<size_t>(RVGL_StringLastCharPos(value.c_str(), -31)));
    }
    if (itemIndex != 0 && g_connectionMenuPanel.selectedItem == itemIndex &&
        !IsArchipelagoConnectionPending() && ((Platform::GetMonotonicTimeMs() / 256) & 1) == 0) {
        value += '_';
    }
    // Native menu rows are 16 pixels apart, with a 32-pixel label/value gap.
    const float x = slot->textX + slot->labelWidth + 32.0f;
    const float y = slot->textY + itemIndex * 16.0f;
    RVGL_DrawUIText(x, y, 8.0f, 12.0f, g_connectionMenuItems[itemIndex].flags.enabled ? 0xffebebeb : 0xff464646,
        value.data(), slot->valueWidth, 0);
}

void UpdateConnectionMenuState() {
    const bool pending = IsArchipelagoConnectionPending();
    const bool connected = IsArchipelagoSlotConnected();
    g_menuLocaleOverrides[4].replacement = pending ? "Connecting..." : connected ? "Connected" : "Connect";
    for (int i = 1; i < 3; ++i) {
        g_connectionMenuItems[i].flags.enabled = !pending;
    }
    // Connected is a read-only status: greyed out and not selectable as an action.
    g_connectionMenuItems[3].flags.selectable = !connected;
    g_connectionMenuItems[3].flags.enabled = !pending && !connected;
}

void RestoreConnectionMenuLocaleStrings() {
    // The title is shared with the main-menu entry, so keep it when returning there.
    for (int i = 1; i < 5; ++i) {
        RestoreLocaleString(g_menuLocaleOverrides[i]);
    }
}

void BuildConnectionMenu(int slotIndex) {
    // Set both the status and row flags before RVGL draws the form's first frame.
    UpdateConnectionMenuState();
    for (auto& localeOverride : g_menuLocaleOverrides) {
        OverrideLocaleString(localeOverride);
    }
    g_connectionMenuPanel.selectedItem = 1;
    g_pasteShortcutHeld = false;
    // Close after an attempt succeeds, but let an already-connected player view the form.
    g_closeMenuAfterConnection = IsArchipelagoConnectionPending();
    for (auto& menuItem : g_connectionMenuItems) {
        RVGL_RegisterMenuItemInActiveMenu(slotIndex, reinterpret_cast<int*>(&menuItem));
    }
}

bool HandleConnectionMenuAction(int slotIndex, uint32_t action) {
    if (action == kCancel) {
        g_closeMenuAfterConnection = false;
        if (IsArchipelagoConnectionPending()) {
            CancelArchipelagoConnection();
        }
    } else if (IsArchipelagoConnectionPending()) {
        return false;
    } else if (action == kConfirm) {
        // Confirm only submits Connect; field navigation uses the native up/down actions.
        if (g_connectionMenuPanel.selectedItem != 3 || IsArchipelagoSlotConnected()) {
            return false;
        }
        g_closeMenuAfterConnection = RequestArchipelagoConnection(g_serverUrlInput, g_passwordInput);
        return g_closeMenuAfterConnection;
    }
    const bool result = RVGL_HandleGenericMenuAction(slotIndex, action);
    if (action == kCancel) {
        RestoreConnectionMenuLocaleStrings();
    }
    return result;
}

void InitializeMenu() {
    if (g_connectionMenuInitialized) {
        return;
    }
    // The native Join IP panel occupies 0x60 bytes; parent/selection are owned by this copy.
    g_connectionMenuPanel = *reinterpret_cast<const MenuPanelDescriptor*>(AbsFromRva(RVA_JOIN_IP_MENU_PANEL));
    g_connectionMenuPanel.titleLabel = kTitleLabel;
    g_connectionMenuPanel.build = BuildConnectionMenu;
    g_connectionMenuPanel.handleAction = HandleConnectionMenuAction;
    g_connectionMenuPanel.parent = nullptr;
    g_archipelagoMainMenuItem = *reinterpret_cast<MenuItemDescriptor*>(AbsFromRva(RVA_MAIN_MENU_QUIT_ITEM));
    g_archipelagoMainMenuItem.labelId = kTitleLabel;
    // At +0x10, navigation rows hold their destination panel instead of a numeric binding.
    g_archipelagoMainMenuItem.valueBinding = reinterpret_cast<NumericMenuValue*>(&g_connectionMenuPanel);
    for (int i = 0; i < 4; ++i) {
        g_connectionMenuItems[i].labelId = kTitleLabel + i + 1;
        // Native flags: bit 0 = selectable, bit 1 = enabled. Skip the read-only slot.
        g_connectionMenuItems[i].flags.selectable = i != 0;
        g_connectionMenuItems[i].flags.enabled = i != 0;
        g_connectionMenuItems[i].valueWidth = i == 3 ? 0.0f : 256.0f;
        g_connectionMenuItems[i].drawValue = i == 3 ? nullptr : DrawFormValue;
    }
    g_connectionMenuInitialized = true;
}

} // anonymous namespace

void Hook_BuildMainMenu(int slotIndex) {
    Orig_BuildMainMenu(slotIndex);
    if (HasArchipelagoMetadata()) {
        auto* slot = GetMenuPanelSlot(slotIndex);
        // Archipelago fixes the profile for this launch. Remove Select Profile
        // from the native rows before adding the Archipelago entry.
        const auto menuItemsEnd = std::remove_if(slot->items, slot->items + slot->itemCount,
            [](const MenuItemDescriptor* item) { return item->labelId == kSelectProfileLabel; });
        // The native menu has at most one Select Profile row.
        if (menuItemsEnd != slot->items + slot->itemCount) {
            --slot->itemCount;
        }
        // Archipelago mode lasts for the process, so edit the native descriptor directly.
        // BuildMainMenu always registers Start Race first.
        g_startRaceMainMenuItem = slot->items[0];
        UpdateStartRaceMenuState(slotIndex);
        InitializeMenu();
        OverrideLocaleString(g_menuLocaleOverrides[0]);
        RVGL_RegisterMenuItemInActiveMenu(slotIndex, reinterpret_cast<int*>(&g_archipelagoMainMenuItem));
        // BuildMainMenu always registers Quit last. Put our new row just before it.
        // Its index stays the same on each rebuild, so native selection handling suffices.
        std::swap(slot->items[slot->itemCount - 1], slot->items[slot->itemCount - 2]);
    }
}

bool Hook_HandleMainMenuAction(int slotIndex, uint32_t action) {
    const bool result = Orig_HandleMainMenuAction(slotIndex, action);
    if (g_connectionMenuInitialized && HasArchipelagoMetadata()) {
        auto* slot = GetMenuPanelSlot(slotIndex);
        // Like Mod Settings, retain the shared title when opening our submenu.
        // Check the destination because Back on the main menu is ignored by RVGL.
        const bool leavingMainMenu = slot->nextPanel != slot->panel;
        const bool openingArchipelago = slot->nextPanel == &g_connectionMenuPanel;
        if (leavingMainMenu && !openingArchipelago) {
            RestoreLocaleString(g_menuLocaleOverrides[0]);
        }
    }
    return result;
}

void ResetArchipelagoMenuProfile(const std::string& server) {
    g_serverUrlInput = server;
    g_passwordInput.clear();
    g_pasteShortcutHeld = false;
    g_closeMenuAfterConnection = false;
}

void UpdateArchipelagoMenu() {
    if (!g_connectionMenuInitialized) {
        return;
    }
    // Startup auto-connect can deliver the first car while the main menu is open.
    UpdateStartRaceMenuState(0);
    // Update only while the Archipelago connection menu is displayed in the
    // primary slot and is not transitioning to another menu.
    auto* slot = GetMenuPanelSlot(0);
    if (slot == nullptr || slot->panel != &g_connectionMenuPanel || slot->nextPanel != &g_connectionMenuPanel) {
        return;
    }
    const char* previousActionLabel = g_menuLocaleOverrides[4].replacement;
    UpdateConnectionMenuState();
    // Only the action label changes while the form is open; static labels stay put.
    if (g_menuLocaleOverrides[4].replacement != previousActionLabel) {
        OverrideLocaleString(g_menuLocaleOverrides[4]);
    }

    if (g_closeMenuAfterConnection && IsArchipelagoSlotConnected()) {
        g_closeMenuAfterConnection = false;
        // After successful authentication, return to the main menu, which RVGL
        // records as this panel's parent when opening the connection menu.
        RVGL_ActivateMenuDisplaySlot(0, g_connectionMenuPanel.parent);
        RestoreConnectionMenuLocaleStrings();
    }
}

} // namespace Randomizer
