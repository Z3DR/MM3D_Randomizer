#include <dirent.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>
#include <cmath>

#include "cosmetics.hpp"
#include "custom_music.hpp"
#include "menu.hpp"
#include "patch.hpp"
#include "preset.hpp"
#include "version.hpp"
#include "settings.hpp"
#include "spoiler_log.hpp"
#include "location_access.hpp"
#include "debug.hpp"
#include "ui.hpp"

using namespace Settings;

namespace {
  bool seedChanged;
  u16 pastSeedLength;
  PrintConsole /* topScreen, */ bottomScreen;
  u16 settingBound = 0;
  std::vector<std::string> presetEntries;
  std::vector<Menu*> menuList;
  Option* currentSetting;
  Menu* currentMenu;

  // transient status message shown in the top-screen info panel
  std::string toastMsg;
  u32 toastColor;
  // result of the last save-preset action, shown while in SAVE_PRESET mode
  std::string savePresetMsg;
  bool savePresetOk;
  // scroll offset for plain item/preset lists
  u16 listScroll = 0;

  // ——— bottom screen layout ———
  constexpr float HDR_H    = 26.0f;
  constexpr float LIST_TOP = 30.0f;
  constexpr float ROW_H    = 14.5f;
  constexpr float FOOT_TOP = 221.0f;
  constexpr int   LIST_VISIBLE = MAX_SUBMENU_SETTINGS_ON_SCREEN;
  constexpr float TXT = 0.44f;

  void SetToast(const std::string& msg, u32 color) {
    toastMsg = msg;
    toastColor = color;
  }
}

void ClearDescription() {
  toastMsg.clear();
}

static bool IsSelectable(const Option* option) {
  return !option->IsLocked() && !option->IsHidden();
}

static bool HasSelectableOption(const Menu* menu) {
  for (const Option* option : *menu->settingsList) {
    if (IsSelectable(option)) {
      return true;
    }
  }
  return false;
}

void MenuInit() {
  Settings::InitSettings();

  seedChanged = false;
  pastSeedLength = Settings::seed.length();

  Menu* main = new Menu("Main", MenuType::MainMenu, &Settings::mainMenu, MAIN_MENU);
  menuList.push_back(main);
  currentMenu = main;

  srand(time(NULL));

  // Create directories
  FS_Archive sdmcArchive;
  if (R_SUCCEEDED(FSUSER_OpenArchive(&sdmcArchive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) {
    InitLogDirectories(sdmcArchive);
    CreatePresetDirectories(sdmcArchive);
    CustomMusic::CreateDirectories(sdmcArchive);

    FSUSER_CloseArchive(sdmcArchive);
  } else {
    while (aptMainLoop()) {
      hidScanInput();
      if (hidKeysHeld() & KEY_B) {
        break;
      }
      UI::FrameBegin();
      UI::SceneTop();
      UI::RectGradV(0, 0, UI::TopW, UI::TopH, UI::ColBgTop, UI::ColBgTopBot);
      UI::Panel(30, 70, 340, 100);
      UI::TextCentered("Failed to create directories.", 200, 82, 0.55f, UI::ColBad);
      UI::TextCentered("Spoiler logs won't be written.", 200, 108, 0.45f, UI::ColText);
      UI::TextCentered("Loading presets might crash.", 200, 124, 0.45f, UI::ColText);
      UI::TextCentered(u8"Press  to continue.", 200, 146, 0.45f, UI::ColTextDim);
      UI::SceneBottom();
      UI::FrameEnd();
    }
  }

  //If cached presets exist, load them
  LoadCachedSettings();
  LoadCachedCosmetics();
  //If Randomize all settings in a category is selected
  //Re-randomize them
  Settings::RandomizeAllSettings();

  // repaint the whole frame whenever blocking logic code prints progress
  UI::SetRedrawCallback(MenuDraw);
}

void MoveCursor(u32 kDown) {
  //Option sub menus need special checking for locked options
  if (currentMenu->mode == OPTION_SUB_MENU) {
    //Nothing to move to, and the loop below would never find an option
    if (!HasSelectableOption(currentMenu)) {
      SetToast("No locations available in this category\n to exclude due to current settings", UI::ColBad);
      return;
    }
    //Loop through settings until an unlocked one is reached
    do {
      if ((kDown & KEY_DUP) != 0) {
        currentMenu->menuIdx--;
      }
      if ((kDown & KEY_DDOWN) != 0)  {
        currentMenu->menuIdx++;
      }

      //Bounds checking
      if (currentMenu->menuIdx == currentMenu->settingsList->size()) {
        currentMenu->menuIdx = 0;
      } else if (currentMenu->menuIdx == 0xFFFF) {
        currentMenu->menuIdx = static_cast<u16>(currentMenu->settingsList->size() - 1);
      }

      currentSetting = currentMenu->settingsList->at(currentMenu->menuIdx);
    } while (currentSetting->IsLocked() || currentSetting->IsHidden());
  }
  //All other menus except reset-to-defaults confirmation
  else if (currentMenu->mode != RESET_TO_DEFAULTS) {
    if (kDown & KEY_DUP) {
      currentMenu->menuIdx--;
    }
    if (kDown & KEY_DDOWN) {
      currentMenu->menuIdx++;
    }

    //Bounds checking
    u16 max = -1;
    if (currentMenu->mode == LOAD_PRESET || currentMenu->mode == DELETE_PRESET) { //Number of presets if applicable
      max = presetEntries.size();
    } else if (currentMenu->mode == GENERATE_MODE) { //Generate menu: 2 options
      max = 2;
    } else if (currentMenu->itemsList != nullptr) {
      max = currentMenu->itemsList->size(); //Default max: Number of items in menu
    }
    if (currentMenu->menuIdx == max) {
      currentMenu->menuIdx = 0;
    } else if (currentMenu->menuIdx == 0xFFFF) {
      currentMenu->menuIdx = max - 1;
    }
    //Scroll Check
    if (currentMenu->menuIdx > currentMenu->settingBound + (MAX_SUBMENUS_ON_SCREEN - 1)) {
      currentMenu->settingBound = currentMenu->menuIdx - (MAX_SUBMENUS_ON_SCREEN - 1);
    } else if (currentMenu->menuIdx < currentMenu->settingBound) {
      currentMenu->settingBound = currentMenu->menuIdx;
    }
  }
}

void MenuUpdate(u32 kDown) {
  toastMsg.clear();

  //Check for menu change
  //If user pressed A on a non-option, non-action menu, they're navigating to a new menu
  if (kDown & KEY_A && currentMenu->mode != OPTION_SUB_MENU && currentMenu->type != MenuType::Action) {
    if (currentMenu->itemsList->size() > currentMenu->menuIdx) {
      Menu* newMenu;
      newMenu = currentMenu->itemsList->at(currentMenu->menuIdx);
      menuList.push_back(newMenu);
      currentMenu = menuList.back();
      ModeChangeInit();
      kDown = 0;
    }
  }
  else if (kDown & KEY_A && currentMenu->mode == OPTION_SUB_MENU && currentSetting->GetSubMenu() != nullptr) {
    menuList.push_back(currentSetting->GetSubMenu());
    currentMenu = menuList.back();
    ModeChangeInit();
    kDown = 0;
  }
  //if they're pressing B in the inputs menu check if any options are the same
    if (kDown & KEY_B && currentMenu->name == customInputs.name){
     if (!CheckCustomButtons())
     {
       SetToast("You cannot have duplicate button combinations!", UI::ColBad);
      //  CitraPrint("Checking Custom Button in Menus");
     }
     else
     {
      menuList.pop_back();
      currentMenu = menuList.back();
      ModeChangeInit();
      kDown = 0;
     }
    }
  //If they pressed B on any menu other than main, go backwards to the previous menu
  else if (kDown & KEY_B && currentMenu->mode != MAIN_MENU) {

    //Want to reset generate menu when leaving
    if (currentMenu->mode == POST_GENERATE) {
      currentMenu->mode = GENERATE_MODE;
    }
    menuList.pop_back();
    currentMenu = menuList.back();
    ModeChangeInit();
    kDown = 0;
  }

  if (currentMenu->mode != GENERATE_MODE) {

    //New Random Seed
    if (kDown & KEY_Y) {
      Settings::seed = std::to_string(rand());
    }

    //Input Custom Seed

    if (kDown & KEY_X) {
      Settings::seed = GetInput("Enter Seed");
    }
  }

  //Update current menu (if applicable)
  MoveCursor(kDown); //Move cursor, if applicable
  if (currentMenu->mode == MAIN_MENU) {
    ClearDescription();
  } else if (currentMenu->mode == OPTION_SUB_MENU) {
    UpdateOptionSubMenu(kDown);
  } else if (currentMenu->mode == LOAD_PRESET) {
    UpdatePresetsMenu(kDown);
  } else if (currentMenu->mode == DELETE_PRESET) {
    UpdatePresetsMenu(kDown);
  } else if (currentMenu->mode == RESET_TO_DEFAULTS) {
    UpdateResetToDefaultsMenu(kDown);
  } else if (currentMenu->mode == GENERATE_MODE) {
    UpdateGenerateMenu(kDown);
  }
}

void ModeChangeInit() {
  if (currentMenu->mode == OPTION_SUB_MENU) {
    const size_t count = currentMenu->settingsList->size();
    if (currentMenu->menuIdx >= count) {
      currentMenu->menuIdx = 0;
    }
    for (size_t i = 0; i < count; i++) {
      const u16 idx = (currentMenu->menuIdx + i) % count;
      if (IsSelectable(currentMenu->settingsList->at(idx))) {
        currentMenu->menuIdx = idx;
        break;
      }
    }
    currentSetting = currentMenu->settingsList->at(currentMenu->menuIdx);

  } else if (currentMenu->mode == SAVE_PRESET) {
    ClearDescription();
   if (SaveSpecifiedPreset(GetInput("Preset Name").substr(0, 19), OptionCategory::Setting)) {
      savePresetMsg = "Preset saved!";
      savePresetOk = true;
    } else {
      savePresetMsg = "Failed to save preset.";
      savePresetOk = false;
    }

  } else if (currentMenu->mode == LOAD_PRESET || currentMenu->mode == DELETE_PRESET) {
    presetEntries = GetSettingsPresets();

  } else if (currentMenu->mode == GENERATE_MODE) {

  }

}

static bool IsCustomColorSelected() {
  return currentSetting->GetSelectedOptionText().compare(0, 8, Cosmetics::CUSTOM_COLOR_PREFIX) == 0;
}

static void EnterCustomCosmeticColor() {
    // 1. Initial RGB/HSV math setup
    std::string currentHex = "";
    float hue = 0.0f;        // 0.0 to 360.0
    float saturation = 1.0f; // 0.0 to 1.0
    float value = 1.0f;      // 0.0 to 1.0

    // Extract initial color if current setting holds a valid custom hex
    if (Settings::TunicColorPreview(currentSetting, currentHex) && currentHex.length() == 6) {
        u32 initialRgb = std::strtoul(currentHex.c_str(), nullptr, 16);
        float r = ((initialRgb >> 16) & 0xFF) / 255.0f;
        float g = ((initialRgb >> 8) & 0xFF) / 255.0f;
        float b = (initialRgb & 0xFF) / 255.0f;

        float cmax = std::max({r, g, b});
        float cmin = std::min({r, g, b});
        float diff = cmax - cmin;

        value = cmax;
        saturation = (cmax == 0.0f) ? 0.0f : (diff / cmax);

        if (diff > 0.00001f) {
            if (cmax == r)      hue = 60.0f * fmodf(((g - b) / diff), 6.0f);
            else if (cmax == g) hue = 60.0f * (((b - r) / diff) + 2.0f);
            else if (cmax == b) hue = 60.0f * (((r - g) / diff) + 4.0f);
            if (hue < 0.0f)     hue += 360.0f;
        }
    }

    // Touch layout bounds on the 3DS Bottom Screen (320x240)
    constexpr float wheelX = 20.0f;
    constexpr float wheelY = 35.0f;
    constexpr float wheelW = 200.0f;
    constexpr float wheelH = 150.0f;

    constexpr float barX = 235.0f;
    constexpr float barY = 35.0f;
    constexpr float barW = 25.0f;
    constexpr float barH = 150.0f;

    bool confirmed = false;
    bool cancelled = false;

    // Helper lambda for HSV -> RGB color conversion
    auto HSVtoRGB = [](float h, float s, float v) -> u32 {
        float c = v * s;
        float x = c * (1.0f - std::fabs(fmodf(h / 60.0f, 2.0f) - 1.0f));
        float m = v - c;

        float r = 0, g = 0, b = 0;
        if (h >= 0 && h < 60)        { r = c; g = x; b = 0; }
        else if (h >= 60 && h < 120)  { r = x; g = c; b = 0; }
        else if (h >= 120 && h < 180) { r = 0; g = c; b = x; }
        else if (h >= 180 && h < 240) { r = 0; g = x; b = c; }
        else if (h >= 240 && h < 300) { r = x; g = 0; b = c; }
        else                         { r = c; g = 0; b = x; }

        u8 finalR = static_cast<u8>((r + m) * 255.0f);
        u8 finalG = static_cast<u8>((g + m) * 255.0f);
        u8 finalB = static_cast<u8>((b + m) * 255.0f);

        return C2D_Color32(finalR, finalG, finalB, 0xFF);
    };

    // Helper lambda for generating a random color
    auto GenerateRandomColor = [&]() {
        hue = (float)(std::rand() % 360);
        saturation = 0.2f + ((float)(std::rand() % 81) / 100.0f); // 0.2 to 1.0
        value = 0.3f + ((float)(std::rand() % 71) / 100.0f);      // 0.3 to 1.0
    };

    // Helper lambda for drawing outlined box panels directly via UI::Rect
    auto DrawBoxLocal = [](float x, float y, float w, float h, u32 bgColor, u32 borderColor) {
        if (bgColor != 0) {
            UI::Rect(x, y, w, h, bgColor);
        }
        UI::Rect(x, y, w, 1.0f, borderColor);                 // Top border
        UI::Rect(x, y + h - 1.0f, w, 1.0f, borderColor);      // Bottom border
        UI::Rect(x, y, 1.0f, h, borderColor);                 // Left border
        UI::Rect(x + w - 1.0f, y, 1.0f, h, borderColor);      // Right border
    };

    // 2. Interactive Input and Rendering Loop
    while (aptMainLoop() && !confirmed && !cancelled) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_B) {
            cancelled = true;
            break;
        }
        if (kDown & KEY_A) {
            confirmed = true;
            break;
        }

        // --- Press Y to Generate Random Color ---
        if (kDown & KEY_Y) {
            GenerateRandomColor();
        }

        // --- Circle Pad Controls (Move Hue/Saturation Selector) ---
        circlePosition cpos;
        hidCircleRead(&cpos);

        // Deadzone check for Circle Pad
        if (std::abs(cpos.dx) > 15 || std::abs(cpos.dy) > 15) {
            constexpr float circleSpeed = 1.5f; // Adjustment sensitivity

            // Move Hue horizontally
            hue += (cpos.dx / 156.0f) * circleSpeed;
            if (hue < 0.0f) hue += 360.0f;
            if (hue >= 360.0f) hue -= 360.0f;

            // Move Saturation vertically (Up increases saturation)
            saturation += (cpos.dy / 156.0f) * (circleSpeed / 100.0f);
            saturation = std::clamp(saturation, 0.0f, 1.0f);
        }

        // --- D-Pad Controls (Adjust Brightness/Value) ---
        constexpr float dpadValueSpeed = 0.015f;
        if (kHeld & KEY_DUP) {
            value = std::min(1.0f, value + dpadValueSpeed);
        }
        if (kHeld & KEY_DDOWN) {
            value = std::max(0.0f, value - dpadValueSpeed);
        }

        // --- Touch Position Handling ---
        if (kHeld & KEY_TOUCH) {
            touchPosition touch;
            hidTouchRead(&touch);

            // Tapping inside the Hue/Saturation Palette Box
            if (touch.px >= wheelX && touch.px <= (wheelX + wheelW) &&
                touch.py >= wheelY && touch.py <= (wheelY + wheelH)) {
                hue = ((touch.px - wheelX) / wheelW) * 360.0f;
                saturation = 1.0f - ((touch.py - wheelY) / wheelH);
            }
            // Tapping inside the Value/Brightness Bar
            else if (touch.px >= barX && touch.px <= (barX + barW) &&
                     touch.py >= barY && touch.py <= (barY + barH)) {
                value = 1.0f - ((touch.py - barY) / barH);
            }
            // OK Button bounds: X[10..105], Y[195..225]
            else if ((kDown & KEY_TOUCH) && touch.px >= 10.0f && touch.px <= 105.0f && touch.py >= 195.0f && touch.py <= 225.0f) {
                confirmed = true;
            }
            // Cancel Button bounds: X[112..207], Y[195..225]
            else if ((kDown & KEY_TOUCH) && touch.px >= 112.0f && touch.px <= 207.0f && touch.py >= 195.0f && touch.py <= 225.0f) {
                cancelled = true;
            }
            // Random Button bounds: X[215..310], Y[195..225]
            else if ((kDown & KEY_TOUCH) && touch.px >= 215.0f && touch.px <= 310.0f && touch.py >= 195.0f && touch.py <= 225.0f) {
                GenerateRandomColor();
            }
        }

        u32 selectedColor = HSVtoRGB(hue, saturation, value);

        // Render Frame
        UI::FrameBegin();

        // Custom Bottom Screen Color Picker Scene
        UI::SceneBottom();

        // Render Top Header Banner (Height: 25px)
        UI::Rect(0.0f, 0.0f, 320.0f, 25.0f, UI::ColHeader);
        UI::Rect(0.0f, 24.0f, 320.0f, 1.0f, UI::ColHeaderEdge);
        UI::TextCentered("Select Custom Color", 160.0f, 4.0f, 0.5f, UI::ColText);

        // Render 2D Spectrum Box (X: Hue 0->360, Y: Saturation 1->0)
        constexpr float stepX = 5.0f;
        constexpr float stepY = 5.0f;
        for (float x = 0; x < wheelW; x += stepX) {
            float sampleH = (x / wheelW) * 360.0f;
            for (float y = 0; y < wheelH; y += stepY) {
                float sampleS = 1.0f - (y / wheelH);
                u32 col = HSVtoRGB(sampleH, sampleS, value);
                UI::Rect(wheelX + x, wheelY + y, stepX, stepY, col);
            }
        }
        DrawBoxLocal(wheelX - 1.0f, wheelY - 1.0f, wheelW + 2.0f, wheelH + 2.0f, 0, UI::ColBorder);

        // Marker indicator on Hue/Saturation Spectrum Box
        float cursorX = wheelX + (hue / 360.0f) * wheelW;
        float cursorY = wheelY + (1.0f - saturation) * wheelH;
        UI::Rect(cursorX - 3.0f, cursorY - 3.0f, 6.0f, 6.0f, C2D_Color32(0, 0, 0, 255));
        UI::Rect(cursorX - 2.0f, cursorY - 2.0f, 4.0f, 4.0f, C2D_Color32(255, 255, 255, 255));

        // Render Brightness/Value Gradient Bar
        constexpr float barStepY = 3.0f;
        for (float y = 0; y < barH; y += barStepY) {
            float sampleV = 1.0f - (y / barH);
            u32 col = HSVtoRGB(hue, saturation, sampleV);
            UI::Rect(barX, barY + y, barW, barStepY, col);
        }
        DrawBoxLocal(barX - 1.0f, barY - 1.0f, barW + 2.0f, barH + 2.0f, 0, UI::ColBorder);

        // Brightness indicator line
        float barCursorY = barY + (1.0f - value) * barH;
        UI::Rect(barX - 3.0f, barCursorY - 1.0f, barW + 6.0f, 3.0f, C2D_Color32(255, 255, 255, 255));

        // Live Selected Color Preview Box
        DrawBoxLocal(270.0f, 35.0f, 35.0f, 150.0f, selectedColor, UI::ColBorder);

        // Touch Control Buttons at Bottom
        // OK Button
        DrawBoxLocal(10.0f, 195.0f, 95.0f, 30.0f, UI::ColHeader, UI::ColBorder);
        UI::TextCentered("OK (A)", 57.5f, 202.0f, 0.42f, UI::ColGood);

        // Cancel Button
        DrawBoxLocal(112.0f, 195.0f, 95.0f, 30.0f, UI::ColHeader, UI::ColBorder);
        UI::TextCentered("Cancel (B)", 159.5f, 202.0f, 0.42f, UI::ColBad);

        // Random Button
        DrawBoxLocal(215.0f, 195.0f, 95.0f, 30.0f, UI::ColHeader, UI::ColBorder);
        UI::TextCentered("Random (Y)", 262.5f, 202.0f, 0.42f, UI::ColAccent);

        UI::FrameEnd();
    }

    // 3. Save Selected Color back to Setting Option Text
    if (confirmed) {
        u32 finalRgb = HSVtoRGB(hue, saturation, value);
        u8 r = (finalRgb) & 0xFF;
        u8 g = (finalRgb >> 8) & 0xFF;
        u8 b = (finalRgb >> 16) & 0xFF;

        char hexBuf[7];
        std::sprintf(hexBuf, "%02X%02X%02X", r, g, b);

        currentSetting->SetSelectedOptionText(Cosmetics::CustomColorOptionText(std::string(hexBuf)));
    }
}

void UpdateOptionSubMenu(u32 kDown) {
  const bool editColor = (kDown & KEY_A) != 0 && IsCustomColorSelected();

  if ((kDown & KEY_DRIGHT) != 0) {
    currentSetting->NextOptionIndex();
  }
  if ((kDown & KEY_DLEFT) != 0) {
    currentSetting->PrevOptionIndex();
  }
  if ((kDown & KEY_A) != 0 && !editColor) {
    currentSetting->NextOptionIndex();
  }

  // Bounds checking
  currentSetting->SanitizeSelectedOptionIndex();

  currentSetting->SetVariable();
  Settings::ForceChange(kDown, currentSetting);
  if (editColor) {
    EnterCustomCosmeticColor();
  }
}

void UpdatePresetsMenu(u32 kDown) {
  //clear any potential message
  ClearDescription();
  if (kDown & KEY_A && currentMenu->mode == LOAD_PRESET && !presetEntries.empty()) {
    if (LoadPreset(presetEntries[currentMenu->menuIdx], OptionCategory::Setting)) {
      Settings::ResolveExcludedLocationConflicts();
      Settings::RandomizeAllSettings(); //hide what the preset leaves to chance
      for (Menu* menu : Settings::GetAllOptionMenus()) {
        menu->ResetMenuIndex();
      }
      printf("\x1b[24;5HPreset Loaded!");
      SetToast("Preset loaded!", UI::ColGood);
    } else {
      SetToast("Failed to load preset.", UI::ColBad);
    }
  } else if (kDown & KEY_A && currentMenu->mode == DELETE_PRESET && !presetEntries.empty()) {
    if (DeletePreset(presetEntries[currentMenu->menuIdx], OptionCategory::Setting)) {
      presetEntries.erase(presetEntries.begin() + currentMenu->menuIdx);
      if(currentMenu->menuIdx == presetEntries.size()) { //Catch when last preset is deleted
        currentMenu->menuIdx--;
      }
      SetToast("Preset deleted.", UI::ColGood);
    } else {
      SetToast("Failed to delete preset.", UI::ColBad);
    }
  }
}

void UpdateResetToDefaultsMenu(u32 kDown) {
  //clear any potential message
  ClearDescription();
  if (kDown & KEY_A) {
    Settings::SetDefaultSettings();
    SetToast("Settings have been reset to defaults.", UI::ColGood);
  }
}

void UpdateGenerateMenu(u32 kDown) {
        GenerateRandomizer();
        //This is just a dummy mode to stop the prompt from appearing again
        currentMenu->mode = POST_GENERATE;
        }

void PrintMainMenu() {
  printf("\x1b[0;%dHMain Settings", 1+(BOTTOM_WIDTH-13)/2);

  for (u8 i = 0; i < MAX_SUBMENUS_ON_SCREEN; i++) {
    if (i >= Settings::mainMenu.size()) break;

    Menu* menu = Settings::mainMenu[i];

    u8 row = 3 + i;
    //make the current menu green
    if (currentMenu->menuIdx == i) {
      printf("\x1b[%d;%dH%s>",  row,  2, GREEN);
      printf("\x1b[%d;%dH%s%s", row,  3, menu->name.c_str(), RESET);
    } else {
      printf("\x1b[%d;%dH%s",   row,  3, menu->name.c_str());
    }
  }
}

void PrintOptionSubMenu() {
  //bounds checking incase settings go off screen
  //this is complicated to account for hidden settings and there's probably a better way to do it
  u16 hiddenSettings = 0;
  u16 visibleSettings = 0;
  for (u16 i = currentMenu->settingBound; visibleSettings < MAX_SUBMENU_SETTINGS_ON_SCREEN; i++) {
    if (i >= currentMenu->settingsList->size()) {
      break;
    }
    if (currentMenu->settingsList->at(i)->IsHidden()) {
      hiddenSettings++;
    } else {
      visibleSettings++;
    }
  }
  if (currentMenu->menuIdx >= currentMenu->settingBound + MAX_SUBMENU_SETTINGS_ON_SCREEN + hiddenSettings) {
    currentMenu->settingBound = currentMenu->menuIdx;
    u8 offset = 0;
    //skip over hidden settings
    while (offset < MAX_SUBMENU_SETTINGS_ON_SCREEN - 1) {
      currentMenu->settingBound--; 
      if (currentMenu->settingBound == 0) {
        break;
      }
      offset += currentMenu->settingsList->at(currentMenu->settingBound)->IsHidden() ? 0 : 1;
    }
  } else if (currentMenu->menuIdx < currentMenu->settingBound)  {
    currentMenu->settingBound = currentMenu->menuIdx;
  }

  //print menu name
  printf("\x1b[0;%dH%s", 1+(BOTTOM_WIDTH-currentMenu->name.length())/2, currentMenu->name.c_str());

  //keep count of hidden settings to not make blank spaces appear in the list
  hiddenSettings = 0;

  for (u8 i = 0; i - hiddenSettings < MAX_SUBMENU_SETTINGS_ON_SCREEN; i++) {
    //break if there are no more settings to print
    if (i + currentMenu->settingBound >= currentMenu->settingsList->size()) break;

    Option* setting = currentMenu->settingsList->at(i + currentMenu->settingBound);

    u8 row = 3 + ((i - hiddenSettings) * 2);
    //make the current setting green
    if (currentMenu->menuIdx == i + currentMenu->settingBound) {
      printf("\x1b[%d;%dH%s>",   row,  1, GREEN);
      printf("\x1b[%d;%dH%s:",   row,  2, setting->GetName().data());
      printf("\x1b[%d;%dH%s%s",  row, 26, setting->GetSelectedOptionText().data(), RESET);
    //dim to make a locked setting grey
    } else if (setting->IsLocked()) {
      printf("\x1b[%d;%dH%s%s:", row,  2, DIM, setting->GetName().data());
      printf("\x1b[%d;%dH%s%s",  row, 26, setting->GetSelectedOptionText().data(), RESET);
    //don't display hidden settings
    } else if (setting->IsHidden()) {
      hiddenSettings++;
      continue;
    } else {
      printf("\x1b[%d;%dH%s:",   row,  2, setting->GetName().data());
      printf("\x1b[%d;%dH%s",    row, 26, setting->GetSelectedOptionText().data());
    }
  }

  PrintOptionDescription();
}

void PrintSubMenu() {
  printf("\x1b[0;%dH%s", 1+(BOTTOM_WIDTH-currentMenu->name.length())/2, currentMenu->name.c_str());

  for (u8 i = 0; i < MAX_SUBMENUS_ON_SCREEN; i++) {
    if (i >= currentMenu->itemsList->size()) break;

    u8 row = 3 + i;
    //make the current menu green
    if (currentMenu->menuIdx == currentMenu->settingBound + i) {
      printf("\x1b[%d;%dH%s>",  row,  2, GREEN);
      printf("\x1b[%d;%dH%s%s", row,  3, currentMenu->itemsList->at(currentMenu->settingBound + i)->name.c_str(), RESET);
    } else {
      printf("\x1b[%d;%dH%s",   row,  3, currentMenu->itemsList->at(currentMenu->settingBound + i)->name.c_str());
    }
  }
}

void PrintPresetsMenu() {
  consoleSelect(&bottomScreen);
  if (presetEntries.empty()) {
    printf("\x1b[10;4HNo Presets Detected!");
    printf("\x1b[12;4HPress B to return to the preset menu.");
    return;
  }

  if(currentMenu->mode == LOAD_PRESET) {
    printf("\x1b[0;%dHSelect a Preset to Load", 1+(BOTTOM_WIDTH-23)/2);
  } else if (currentMenu->mode == DELETE_PRESET) {
    printf("\x1b[0;%dHSelect a Preset to Delete", 1+(BOTTOM_WIDTH-25)/2);
  }

  for (u8 i = 0; i < MAX_SUBMENU_SETTINGS_ON_SCREEN; i++) {
    if (i >= presetEntries.size()) break;

    std::string preset = presetEntries[i];

    u8 row = 3 + (i * 2);
    //make the current preset green
    if (currentMenu->menuIdx == i) {
      printf("\x1b[%d;%dH%s>",  row, 14, GREEN);
      printf("\x1b[%d;%dH%s%s", row, 15, preset.c_str(), RESET);
    } else {
      printf("\x1b[%d;%dH%s",   row, 15, preset.c_str());
    }
  }
}

void PrintResetToDefaultsMenu() {
  consoleSelect(&bottomScreen);
  printf("\x1b[10;4HPress A to reset to default settings.");
  printf("\x1b[12;4HPress B to return to the preset menu.");
}


// void ClearDescription() {
//   consoleSelect(&topScreen);

//   //clear the previous description
//   std::string spaces = "";
//   spaces.append(9 * TOP_WIDTH, ' ');
//   printf("\x1b[22;0H%s", spaces.c_str());
// }

void PrintOptionDescription() {
  ClearDescription();
  std::string_view description = currentSetting->GetSelectedOptionDescription();

  printf("\x1b[22;0H%s", description.data());
}


void GenerateRandomizer() {

    UI::ConsoleGridClear();
    printf("\x1b[6;10HCaching Settings...");

    //After choosing to generate, cache chosen settings for later
    SaveCachedSettings();
    SaveCachedCosmetics();
    printf("Done");

    //if a blank seed was entered, make a random one
    if (Settings::seed.empty()) {
        Settings::seed = std::to_string(rand());
    }
    else if (Settings::seed.rfind("seed_testing_count", 0) == 0) {
        const int count = std::stoi(Settings::seed.substr(18), nullptr);
        Playthrough::Playthrough_Repeat(count);
        return;
    }

    int ret = Playthrough::Playthrough_Init(std::hash<std::string>{}(Settings::seed));
    if (ret < 0) {
      if(ret == -1) { //Failed to generate after 5 tries
        printf("\n\nFailed to generate after 5 tries.\nPress Select to exit or B to go back to the menu.\n");
        return;
      }
      else {
        printf("\n\nError %d with fill.\nPress Select to exit or B to go back to the menu.\n", ret);
        return;
      }
    }
    printf("\x1b[13;10HWriting Patch...");
    if (WriteAllPatches()) {
        printf("Done");
        if (Settings::PlayOption.Value<u8>() == PATCH_CONSOLE) {
            printf("\x1b[15;10HQuit out using the home menu. Then\n");
            printf("\x1b[16;10Henable game patching and launch MM3D!\n");
        }
        else if (Settings::PlayOption.Value<u8>() == PATCH_CITRA) {
            printf("\x1b[15;10HCopy code.ips, exheader.bin and romfs to\n");
            printf("\x1b[16;10Hthe MM3D mods folder, then launch MM3D!\n");
        }


        const auto& randomizerHash = GetRandomizerHash();
        printf("\x1b[18;10HHash:");
        for (size_t i = 0; i < randomizerHash.size(); i++) {
            printf("\x1b[%zu;11H- %s", i + 19, randomizerHash[i].c_str());
        }
    }
    else {
    printf("Failed\nPress Select to exit.\n");
    }
}

//opens up the 3ds software keyboard for getting user input
std::string GetInput(const char* hintText) {
  SwkbdState swkbd;
  char text[60];
  SwkbdButton button = SWKBD_BUTTON_NONE;

  swkbdInit(&swkbd, SWKBD_TYPE_WESTERN, 2, -1);
  swkbdSetValidation(&swkbd, SWKBD_NOTEMPTY_NOTBLANK, SWKBD_FILTER_AT | SWKBD_FILTER_PERCENT | SWKBD_FILTER_BACKSLASH | SWKBD_FILTER_PROFANITY, 2);
  swkbdSetFeatures(&swkbd, SWKBD_MULTILINE);
  swkbdSetHintText(&swkbd, hintText);
  swkbdSetButton(&swkbd, SWKBD_BUTTON_LEFT, "Cancel", false);

  button = swkbdInputText(&swkbd, text, sizeof(text));

  if (button == SWKBD_BUTTON_LEFT) {
    return "";
  }

  return std::string(text);
}

namespace {

bool InGenerateView() {
  return currentMenu->mode == GENERATE_MODE || currentMenu->mode == POST_GENERATE;
}

// Scroll window for plain item/preset lists; keeps the selection visible.
u16 UpdateListScroll(size_t count) {
  if (currentMenu->menuIdx < listScroll) {
    listScroll = currentMenu->menuIdx;
  }
  if (currentMenu->menuIdx >= (u16)(listScroll + LIST_VISIBLE)) {
    listScroll = currentMenu->menuIdx - LIST_VISIBLE + 1;
  }
  u16 maxScroll = count > (size_t)LIST_VISIBLE ? (u16)(count - LIST_VISIBLE) : 0;
  if (listScroll > maxScroll) listScroll = maxScroll;
  return listScroll;
}

// Original PrintOptionSubMenu window logic, kept verbatim: accounts for
// hidden settings so the visible window always holds 13 selectable rows.
void UpdateOptionBounds() {
  u16 hiddenSettings = 0;
  u16 visibleSettings = 0;
  for (u16 i = settingBound; visibleSettings < MAX_SUBMENU_SETTINGS_ON_SCREEN; i++) {
    if (i >= currentMenu->settingsList->size()) {
      break;
    }
    if (currentMenu->settingsList->at(i)->IsHidden()) {
      hiddenSettings++;
    } else {
      visibleSettings++;
    }
  }
  if (currentMenu->menuIdx >= settingBound + MAX_SUBMENU_SETTINGS_ON_SCREEN + hiddenSettings) {
    settingBound = currentMenu->menuIdx;
    u8 offset = 0;
    //skip over hidden settings
    while (offset < MAX_SUBMENU_SETTINGS_ON_SCREEN - 1) {
      settingBound--;
      if (settingBound == 0) {
        break;
      }
      offset += currentMenu->settingsList->at(settingBound)->IsHidden() ? 0 : 1;
    }
  } else if (currentMenu->menuIdx < settingBound)  {
    settingBound = currentMenu->menuIdx;
  }
}

// Indices of the settings currently on screen, top row first.
std::vector<u16> VisibleOptionRows() {
  UpdateOptionBounds();
  std::vector<u16> rows;
  u16 hiddenSettings = 0;
  for (u16 i = 0; i - hiddenSettings < MAX_SUBMENU_SETTINGS_ON_SCREEN; i++) {
    if (i + settingBound >= currentMenu->settingsList->size()) break;
    Option* setting = currentMenu->settingsList->at(i + settingBound);
    if (setting->IsHidden()) {
      hiddenSettings++;
      continue;
    }
    rows.push_back(i + settingBound);
  }
  return rows;
}

void DrawBottomHeader(const std::string& title) {
  UI::Rect(0, 0, UI::BotW, HDR_H, UI::ColHeader);
  UI::Rect(0, HDR_H - 1.5f, UI::BotW, 1.5f, UI::ColHeaderEdge);
  UI::TextCentered(UI::FitToWidth(title, 0.52f, 300.0f), UI::BotW / 2, 4.0f, 0.52f, UI::ColText);
}

void DrawBottomFooter(const std::string& hints, bool backButton) {
  UI::Rect(0, FOOT_TOP, UI::BotW, UI::BotH - FOOT_TOP, UI::ColHeader);
  if (backButton) {
    UI::Text(u8" Back", 8, FOOT_TOP + 2.0f, 0.40f, UI::ColTextDim);
    UI::TextRight(hints, UI::BotW - 8, FOOT_TOP + 2.0f, 0.40f, UI::ColTextDim);
  } else {
    UI::TextCentered(hints, UI::BotW / 2, FOOT_TOP + 2.0f, 0.40f, UI::ColTextDim);
  }
}

void DrawRowHighlight(int row) {
  float y = LIST_TOP + row * ROW_H;
  UI::Rect(0, y, UI::BotW, ROW_H, UI::ColSelBar);
  UI::Rect(0, y, 3.0f, ROW_H, UI::ColSelNotch);
}

// A plain list of names (main menu, sub menus, presets).
void DrawItemList(const std::vector<std::string>& names, u16 selected, bool accentLast) {
  u16 scroll = UpdateListScroll(names.size());
  for (int row = 0; row < LIST_VISIBLE; row++) {
    size_t idx = scroll + row;
    if (idx >= names.size()) break;
    float y = LIST_TOP + row * ROW_H;
    bool isSel = (idx == selected);
    if (isSel) DrawRowHighlight(row);
    u32 col = UI::ColText;
    if (accentLast && idx == names.size() - 1) col = UI::ColAccent;
    UI::Text(UI::FitToWidth(names[idx], TXT, 290.0f), 10, y + 1.0f, TXT, col);
    if (isSel) UI::TextRight(u8"", UI::BotW - 10, y + 1.0f, TXT, UI::ColTextDim);
  }
  UI::ScrollBar(UI::BotW - 4, LIST_TOP, LIST_VISIBLE * ROW_H, names.size(), LIST_VISIBLE, scroll);
}
// Border & Double-Yellow Selection Helpers
void DrawBox(float x, float y, float w, float h, u32 bgCol, u32 borderCol) {
    UI::Rect(x, y, w, h, bgCol);
    UI::Rect(x, y, w, 1.0f, borderCol);             // Top border
    UI::Rect(x, y + h - 1.0f, w, 1.0f, borderCol);     // Bottom border
    UI::Rect(x, y, 1.0f, h, borderCol);             // Left border
    UI::Rect(x + w - 1.0f, y, 1.0f, h, borderCol);     // Right border
}

// Double-Line Yellow Outline Around Bounding Box
void DrawYellowGlow(float x, float y, float w, float h) {
    // Drawn with thin inner offsets to stay inside screen bounds and prevent clipping
    UI::Rect(x, y, w, 2.0f, UI::ColGlow);                 // Top
    UI::Rect(x, y + h - 2.0f, w, 2.0f, UI::ColGlow);     // Bottom
    UI::Rect(x, y, 2.0f, h, UI::ColGlow);                 // Left
    UI::Rect(x + w - 2.0f, y, 2.0f, h, UI::ColGlow);     // Right
}

// Toggle Switch

// A tunic color option's color, with a border so dark colors still show.
void DrawColorSwatch(float x, float y, float w, float h, const std::string& hexStr) {
  const u32 rgb = std::strtoul(hexStr.c_str(), nullptr, 16);
  UI::Rect(x, y, w, h, UI::ColBorder);
  UI::Rect(x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, C2D_Color32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0xFF));
}

void DrawToggle(float x, float y, bool state) {
    float w = 32.0f;
    float h = 13.0f;
    u32 trackColor = state ? UI::ColToggleOn : UI::ColToggleOff;

    // Track frame
    DrawBox(x, y, w, h, trackColor, UI::ColBorder);

    // Dynamic knob position: left when OFF, right when ON
    float knobX = state ? (x + w - 11.0f) : (x + 1.0f);
    UI::Rect(knobX, y + 1.0f, 10.0f, 11.0f, UI::ColKnob);
}

// Updated DrawOptionList incorporating ONLY Changes 2 & 3
void DrawOptionList() {
    std::vector<u16> rows = VisibleOptionRows();
    float rowX = 2.0f;
    float rowW = UI::BotW - 4.0f; // 316.0f

    for (size_t row = 0; row < rows.size(); row++) {
        Option* setting = currentMenu->settingsList->at(rows[row]);
        float y = LIST_TOP + row * ROW_H;
        bool isSel = (rows[row] == currentMenu->menuIdx);
        bool locked = setting->IsLocked();

        // 1. Base option box background & border
        DrawBox(rowX, y, rowW, ROW_H, UI::ColRowBg, UI::ColBorder);

        // 2. Yellow outline drawn AFTER base box so it doesn't get covered
        if (isSel) {
            DrawYellowGlow(rowX, y, rowW, ROW_H);
        }

        // Setting Name - FitToWidth will now strip newlines and fit up to 260px
        u32 nameCol = locked ? UI::ColTextLocked : UI::ColText;
        u32 valCol = locked ? UI::ColTextLocked : (isSel ? UI::ColValue : UI::ColTextDim);
        UI::Text(UI::FitToWidth(setting->GetName(), TXT, 260.0f), rowX + 8.0f, y + 1.0f, TXT, nameCol);

        std::string value = UI::FitToWidth(setting->GetSelectedOptionText(), TXT, 112.0f);

        // 3. Pill Switch with updated toggle positioning, only for settings with two choices
        if (setting->GetSubMenu() != nullptr) {
            UI::TextRight(isSel ? u8"" : ">", UI::BotW - 14, y + 1.0f, TXT, valCol);
        } else if (setting->GetOptionCount() == 2 &&
                   (value == "On" || value == "Off" || value == "Include" || value == "Exclude")) {
            bool isOn = (value == "On" || value == "Exclude");
            DrawToggle(rowX + rowW - 38.0f, y + 1.0f, isOn);
        } else {
            if (isSel && !locked) {
                UI::TextRight("<", 186, y + 1.0f, TXT, UI::ColAccent);
                UI::Text(">", UI::BotW - 14, y + 1.0f, TXT, UI::ColAccent);
                UI::TextCentered(value, (192 + UI::BotW - 18) / 2, y + 1.0f, TXT, valCol);
            } else {
                UI::TextRight(value, UI::BotW - 14, y + 1.0f, TXT, valCol);
            }
        }
    }

    size_t total = 0, first = 0;
    for (size_t i = 0; i < currentMenu->settingsList->size(); i++) {
        if (!currentMenu->settingsList->at(i)->IsHidden()) {
            if (i < settingBound) first++;
            total++;
        }
    }
    UI::ScrollBar(UI::BotW - 4.0f, LIST_TOP, LIST_VISIBLE * ROW_H, total, LIST_VISIBLE, first);
}

void DrawMessageCard(const std::string& line1, u32 col1, const std::string& line2) {
  UI::Panel(20, 84, UI::BotW - 40, 72);
  UI::TextCentered(line1, UI::BotW / 2, 98, 0.50f, col1);
  UI::TextCentered(line2, UI::BotW / 2, 124, 0.42f, UI::ColTextDim);
}

void DrawBottomScreen() {
  switch (currentMenu->mode) {
    case MAIN_MENU: {
      DrawBottomHeader("Main Settings");
      std::vector<std::string> names;
      for (Menu* m : *currentMenu->itemsList) names.push_back(m->name);
      DrawItemList(names, currentMenu->menuIdx, /*accentLast=*/true);
      DrawBottomFooter(u8" Open    New Seed    Enter Seed", false);
      break;
    }
    case SUB_MENU: {
      DrawBottomHeader(currentMenu->name);
      std::vector<std::string> names;
      for (Menu* m : *currentMenu->itemsList) names.push_back(m->name);
      DrawItemList(names, currentMenu->menuIdx, false);
      DrawBottomFooter(u8" Open", true);
      break;
    }
    case OPTION_SUB_MENU: {
      DrawBottomHeader(currentMenu->name);
      DrawOptionList();
      DrawBottomFooter(currentSetting->GetSubMenu() != nullptr ? u8" Open" : u8" Change", true);
      break;
    }
    case LOAD_PRESET:
    case DELETE_PRESET: {
      bool loading = currentMenu->mode == LOAD_PRESET;
      DrawBottomHeader(loading ? "Load Preset" : "Delete Preset");
      if (presetEntries.empty()) {
        DrawMessageCard("No presets detected!", UI::ColTextDim, u8" Return to the preset menu");
      } else {
        DrawItemList(presetEntries, currentMenu->menuIdx, false);
      }
      DrawBottomFooter(loading ? u8" Load" : u8" Delete", true);
      break;
    }
    case SAVE_PRESET: {
      DrawBottomHeader("Save Preset");
      DrawMessageCard(savePresetMsg, savePresetOk ? UI::ColGood : UI::ColBad,
                      u8" Return to the preset menu");
      DrawBottomFooter("", true);
      break;
    }
    case RESET_TO_DEFAULTS: {
      DrawBottomHeader("Reset to Defaults");
      DrawMessageCard(u8" Reset all settings to defaults", UI::ColText,
                      u8" Return to the preset menu");
      DrawBottomFooter(u8" Reset", true);
      break;
    }
    case GENERATE_MODE:
    case POST_GENERATE: {
      DrawBottomHeader("Generate Randomizer");
      DrawMessageCard("Output is shown on the top screen.", UI::ColText,
                      u8" Back    SELECT Quit");
      DrawBottomFooter("Hold L+R to launch MM3D (cartridge)", true);
      break;
    }
  }
}

void DrawTopScreen() {
  UI::RectGradV(0, 0, UI::TopW, UI::TopH, UI::ColBgTop, UI::ColBgTopBot);

  // header
  UI::Rect(0, 0, UI::TopW, 34, UI::ColHeader);
  UI::Rect(0, 32.5f, UI::TopW, 1.5f, UI::ColHeaderEdge);
  UI::TextCentered("Majora's Mask 3D Randomizer", UI::TopW / 2, 5.0f, 0.60f, UI::ColAccent);
  UI::TextRight(RANDOMIZER_VERSION, UI::TopW - 6, 20.0f, 0.32f, UI::ColTextDim);

  if (InGenerateView()) {
    UI::DrawConsolePanel(8, 42, UI::TopW - 16, 190);
    return;
  }

  // seed card
  UI::Panel(8, 42, UI::TopW - 16, 28);
  UI::Text("Seed", 18, 48, 0.45f, UI::ColTextDim);
  if (Settings::seed.empty()) {
    UI::Text("(random at generation)", 62, 48, 0.45f, UI::ColTextDim);
  } else {
    UI::Text(UI::FitToWidth(Settings::seed, 0.45f, 220.0f), 62, 48, 0.45f, UI::ColAccent);
  }
  UI::TextRight(u8" random    enter", UI::TopW - 16, 49, 0.38f, UI::ColTextDim);

  // info / description panel
  UI::Panel(8, 78, UI::TopW - 16, 138);
  if (!toastMsg.empty()) {
    UI::TextCentered(toastMsg, UI::TopW / 2, 86, 0.50f, toastColor);
  } else if (currentMenu->mode == OPTION_SUB_MENU && currentSetting != nullptr) {
    // Erase '\n' completely instead of replacing with a space
    std::string titleName = std::string(currentSetting->GetName());
    titleName.erase(std::remove(titleName.begin(), titleName.end(), '\n'), titleName.end());

    UI::Text(UI::FitToWidth(titleName, 0.50f, 364.0f), 18, 84, 0.50f, UI::ColText);
    UI::Rect(18, 101, UI::TopW - 36, 1.0f, UI::ColPanelEdge);
    UI::TextWrapped(std::string(currentSetting->GetSelectedOptionDescription()),
                    18, 108, 0.44f, UI::ColTextDim, UI::TopW - 36);
    if (titleName == "   Human Tunic" || "   Deku Tunic" || "Goron Tunic" || "Zora Tunic") {
      std::string hexStr;
      // Draw a color swatch 
      float swatchX = 50;
      float swatchY = 175;
      float swatchW = 300;
      float swatchH = 35;

      if (Settings::IsTunicColorOption(currentSetting) && Settings::TunicColorPreview(currentSetting, hexStr)) {
        // Draw a subtle border frame around the larger swatch
        UI::Rect(swatchX - 2.0f, swatchY - 2.0f, swatchW + 4.0f, swatchH + 4.0f, UI::ColBorder);
        DrawColorSwatch(swatchX, swatchY, swatchW, swatchH, hexStr);
      }
    }
} else {
    UI::TextCentered("Pick a category and tune the settings,", UI::TopW / 2, 120, 0.45f, UI::ColTextDim);
    UI::TextCentered("then select Generate Randomizer.", UI::TopW / 2, 136, 0.45f, UI::ColTextDim);
  }

  // legend
  UI::TextCentered(u8" Navigate    Select    Back   SELECT Exit",
                   UI::TopW / 2, 224, 0.38f, UI::ColTextDim);
}

}  // namespace

void MenuDraw() {
  UI::SceneTop();
  DrawTopScreen();
  UI::SceneBottom();
  DrawBottomScreen();
}

// ————————————————————————————————————————————————————————————————
// Touch input: taps synthesize the same button events the D-pad logic
// already handles, so menu behavior stays identical.
// ————————————————————————————————————————————————————————————————
u32 MenuHandleTouch() {
  if (!(hidKeysDown() & KEY_TOUCH)) return 0;
  touchPosition t;
  hidTouchRead(&t);

  // footer back button (everywhere but the main menu)
  if (t.py >= FOOT_TOP && t.px < 70 && currentMenu->mode != MAIN_MENU) {
    return KEY_B;
  }

  // list area
  if (t.py >= LIST_TOP && t.py < LIST_TOP + LIST_VISIBLE * ROW_H) {
    int row = (int)((t.py - LIST_TOP) / ROW_H);

    switch (currentMenu->mode) {
      case OPTION_SUB_MENU: {
        std::vector<u16> rows = VisibleOptionRows();
        if (row >= (int)rows.size()) return 0;
        u16 idx = rows[row];
        Option* setting = currentMenu->settingsList->at(idx);
        if (setting->IsLocked()) return 0;
        if (idx == currentMenu->menuIdx) {
          if (setting->GetSubMenu() != nullptr) return KEY_A;
          // tap the selected row again: left half = previous, right half = next
          return (t.px >= UI::BotW / 2) ? KEY_DRIGHT : KEY_DLEFT;
        }
        currentMenu->menuIdx = idx;
        currentSetting = setting;
        return 0;
      }
      case MAIN_MENU:
      case SUB_MENU: {
        size_t idx = listScroll + row;
        if (currentMenu->itemsList == nullptr || idx >= currentMenu->itemsList->size()) return 0;
        if ((u16)idx == currentMenu->menuIdx) return KEY_A;
        currentMenu->menuIdx = (u16)idx;
        return 0;
      }
      case LOAD_PRESET:
      case DELETE_PRESET: {
        size_t idx = listScroll + row;
        if (idx >= presetEntries.size()) return 0;
        if ((u16)idx == currentMenu->menuIdx) return KEY_A;
        currentMenu->menuIdx = (u16)idx;
        return 0;
      }
      case RESET_TO_DEFAULTS:
        return KEY_A;
      default:
        return 0;
    }
  }

  return 0;
}
