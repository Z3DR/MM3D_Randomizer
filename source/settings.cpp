#include "settings.hpp"

#include <unistd.h>

#include "cosmetics.hpp"
#include "custom_music.hpp"
#include "dungeon.hpp"
#include "fill.hpp"
#include "item_location.hpp"
#include "music.hpp"
#include "sound_effects.hpp"
#include "random.hpp"
#include "version.hpp"
#include "setting_descriptions.hpp"
#include "system.hpp"
#include "keys.hpp"
//#include "../mm3dr/code/include/game/pad.h"

using namespace Cosmetics;
using namespace Dungeon;
using namespace rnd;
using namespace game::pad;
//using namespace Music;

namespace Settings {
  std::string seed;
  std::string version = RANDOMIZER_VERSION;
  std::array<u8, 5> hashIconIndexes;


  std::vector<std::string> bottleOptions = { "None", "Empty Bottle", "Red Potion", "Green Potion", "Blue Potion", "Fairy", "Deku Princess", "Milk", "Half Milk", "Fish", "Bugs", "Big Poe", "Spring Water", "Hot Spring Water", "Zora Egg", "Gold Dust", "Mushroom", "Seahorse", "Chateau Romani", "Mystery Milk", "Spoiled Mystery Milk" };
  std::vector<std::string> healthOptions = { "3 hearts",  "4 hearts",  "5 hearts",  "6 hearts",  "7 hearts",  "8 hearts",  "9 hearts", "10 hearts", "11 hearts", "12 hearts", "13 hearts", "14 hearts", "15 hearts", "16 hearts", "17 hearts", "18 hearts", "19 hearts", "20 hearts" };//,  "1 heart",   "2 hearts"}; // TODO: logic for lower health
  std::vector<std::string> buttonOptions = { "Default", "Start", "Select", "Start + Select", "L + Start", "L + Select", "R + Start", "R + Select", "L + ZL", "L + ZR", "R + ZL", "R + ZR", "ZL + ZR", "ZL + Start", "ZL + Select", "ZR + Start", "ZR + Select"};//L+R not included as its too easy to accidentally do in normal gameplay, can be added later
  std::vector<std::string> spoilerOptions= { "Default", "Start", "Select", "Start + Select", "L + Start", "L + Select", "R + Start", "R + Select"};//ZL + ZR buttons do not work for the spoiler log
  std::vector<std::string> cameraSpeedOptions = { "0.25", "0.5", "0.75", "1.0", "1.25", "1.5", "1.75", "2.0", "2.25", "2.5", "2.75", "3.0", "3.25", "3.5", "3.75", "4.0", "4.25", "4.5", "4.75", "5.0" };

  //Function to avoid accidentally naming the options wrong, as logic.cpp requires these exact names
  std::vector<std::string> GlitchDifficultyOptions(u8 enabledDifficulties) {
      static constexpr std::array glitchDifficulties{ "Novice", "Intermediate", "Advanced", "Expert", "Hero" };

      std::vector<std::string> selectableDifficulties;
      selectableDifficulties.push_back("Disabled");
      for (size_t i = 0; i < glitchDifficulties.size(); i++) {
          if ((enabledDifficulties >> i) & 1) {
              selectableDifficulties.push_back(glitchDifficulties[i]);
          }
      }

      return selectableDifficulties;
  }
  //                                Setting name,              Options,                                                                     Setting Descriptions (assigned in setting_descriptions.cpp)                                                 Category (default: Setting),Default index (default: 0), Default hidden (default: false)
  Option LinksPocketItem = Option::U8("Link's Pocket", { "Dungeon Reward", "Advancement", "Anything", "Nothing" }, { linksPocketDungeonReward, linksPocketAdvancement, linksPocketAnything, linksPocketNothing });

  /*MAIN SETTINGS*/
  
  //Custom Button Mapping
  Option CustomMapButton      = Option::U8("Map",              { buttonOptions }, { customMapButtonDesc },      OptionCategory::Setting, 0);
  Option CustomItemsButton    = Option::U8("Items",            { buttonOptions }, { customItemsButtonDesc },    OptionCategory::Setting, 0);
  Option CustomMasksButton    = Option::U8("Masks",            { buttonOptions }, { customMasksButtonDesc },    OptionCategory::Setting, 0);
  Option CustomNotebookButton = Option::U8("Bombers Notebook", { buttonOptions }, { customNotebookDesc },       OptionCategory::Setting, 1);
  Option IngameSpoilersButton = Option::U8("Ingame Spoiler Log",{ buttonOptions }, { ingameSpoilersButtonDesc }, OptionCategory::Setting, 2);

  std::vector<Option *> customButtons = {
    &CustomMapButton,
    &CustomItemsButton,
    &CustomMasksButton,
    &CustomNotebookButton,
    &IngameSpoilersButton, 
  };
  
  //Mode/Logic Settings
  Option Logic = Option::U8("Logic", { "Glitchless", "No Logic", "Vanilla", "Glitched" }, { logicGlitchless, logicNoLogic, logicVanilla, logicGlitched },OptionCategory::Setting, (u8)LogicSetting::LOGIC_GLITCHLESS);
  Option LocationsReachable = Option::Bool("All Locations Reachable", { "Off", "On" }, { locationsReachableDesc }, OptionCategory::Setting, 1); //All Locations Reachable On
  std::vector<Option*> logicOptions = {
    &Logic,
    &LocationsReachable,
  };

  //Game Settings
  Option SpoilerLog           = Option::U8  ("Spoiler Log",            { "Generate + Hidden", "Generate + Shown", "No Log + Hidden", "No Log + Shown" },
                                                                                                                                                { spoilerLogGenerateHideDesc, spoilerLogGenerateShowDesc, spoilerLogNoLogHideDesc, spoilerLogNoLogShowDesc });
  Option RegionSelect         = Option::Bool("Game Region",            { "NA", "EU" },                                                          { NARegionDesc, EURegionDesc });
  Option PlayOption           = Option::U8  ("Console/Emulator",       { "Console", "Emulator" },                                               { "How will you Play?" });
  Option LanguageSelect       = Option::U8("  Language",               {"", "", "English", "Francais", "Espanol", "Deutsch", "Italiano", ""},   {LanguageDesc});
  Option Version              = Option::U8  ("Game Version",           { "1.0", "1.1" },                                                        { VersionDesc });
  std::vector<Option *> gameOptions = {
    &PlayOption,
    &Version,
    &SpoilerLog,
    &RegionSelect,
    &LanguageSelect,
  };
  //TODO MM3D LOGIC TRICKS
  //Function to make defining logic tricks easier to read
  //Option LogicTrick(std::string setting, std::string_view description) {
  //    return Option::Bool(setting, { "Disabled", "Enabled" }, { description });
  //};
  
  //Detailed Logic Tricks                               ---------------------
  Option ToggleAllTricks                  = Option::U8("All Tricks", {"None", "Novice", "Intermediate", "Expert"},  {ToggleLogicNoneDesc, ToggleLogicNoviceDesc, ToggleLogicIntermediateDesc, ToggleLogicExpertDesc},                                           OptionCategory::Toggle, 0);
  Option ToggleAllNoviceTricks                  = Option::Bool("All Novice Tricks", { "Off", "On" },       { "Toggle all novice tricks" },       OptionCategory::Toggle, 0);
  Option ToggleAllIntermediateTricks            = Option::Bool("All Intermediate Tricks", { "Off", "On" }, { "Toggle all intermediate tricks" }, OptionCategory::Toggle, 0);
  Option ToggleAllExpertTricks                  = Option::Bool("All Expert Tricks", { "Off", "On" },       { "Toggle all expert tricks" },       OptionCategory::Toggle, 0);
  //Option LogicGrottosWithoutAgony         = LogicTrick(" Grotto Access\n   w/o Shard of Agony",       LogicGrottosWithoutAgonyDesc);

  // Novice Tricks
  Option CrossPoisonWater           = Option::Bool("Cross Poison Water", { "Off", "On" }, { crossPoisonWaterDesc }, OptionCategory::Toggle, 0);
  Option ZoraJarsAsGoron           = Option::Bool("Zora Jars As Goron", { "Off", "On" }, { zoraJarsAsGoronDesc }, OptionCategory::Toggle, 0);

  // Intermediate Tricks
  Option UnloadPoisonOctorok        = Option::Bool("Unload Poison Octorok", { "Off", "On" }, { unloadPoisonOctorokDesc }, OptionCategory::Toggle, 0);

  // Expert Tricks
  // TBD

  std::vector<Option *> NoviceTrickOptions = {
     &CrossPoisonWater,
     &ZoraJarsAsGoron,
  };

  std::vector<Option *> IntermediateTrickOptions = {
      &UnloadPoisonOctorok,
  };

  std::vector<Option *> ExpertTrickOptions = {
    //TBD
  };

  Menu noviceTricks       = Menu::SubMenu("Novice Tricks",              &NoviceTrickOptions);
  Menu intermediateTricks = Menu::SubMenu("Intermediate Tricks",        &IntermediateTrickOptions);
  Menu expertTricks       = Menu::SubMenu("Expert Tricks",            &ExpertTrickOptions);

  std::vector<Menu *> trickMenus = {
      &noviceTricks,
      &intermediateTricks,
      // &expertTricks
  };

  Option ToggleAllGlitches                  = Option::U8("All Glitches", {"None", "Novice", "Intermediate", "Expert"},  {ToggleGlitchesNoneDesc, ToggleGlitchesNoviceDesc, ToggleGlitchesIntermediateDesc, ToggleGlitchesExpertDesc},                                           OptionCategory::Toggle, 0);
  Option ToggleAllNoviceGlitches           = Option::Bool("All Novice Glitches", { "Off", "On" }, { "Toggle all novice glitches" }, OptionCategory::Toggle, 0);
  Option ToggleAllIntermediateGlitches     = Option::Bool("All Intermediate Glitches", { "Off", "On" }, { "Toggle all intermediate glitches" }, OptionCategory::Toggle, 0);
  Option ToggleAllExpertGlitches           = Option::Bool("All Expert Glitches", { "Off", "On" }, { "Toggle all expert glitches" }, OptionCategory::Toggle, 0);

  // Novice Glitches
  Option FakeGlitch = Option::U8("Fake Glitch", { "Fake" }, { "This Is Here to not break things" });
  
  // Intermediate Glitches
  // TBD
  
  // Expert Glitches
  Option GoronMissile               = Option::Bool("Goron Missile", { "Off", "On" }, { goronMissileDesc }, OptionCategory::Toggle, 0);
  
  std::vector<Option *> NoviceGlitchOptions = {
      // &FakeGlitch,
  };
  std::vector<Option *> IntermediateGlitchOptions = {
      // &FakeGlitch,
  };

  std::vector<Option *> ExpertGlitchOptions = {
      &GoronMissile,
  };

  Menu noviceGlitches = Menu::SubMenu("Novice Glitches", &NoviceGlitchOptions);
  Menu intermediateGlitches = Menu::SubMenu("Intermediate Glitches", &IntermediateGlitchOptions);
  Menu expertGlitches = Menu::SubMenu("Expert Glitches", &ExpertGlitchOptions);

  std::vector<Menu *> GlitchMenu = {
      // &noviceGlitches,
      // &intermediateGlitches,
      &expertGlitches,
  };

  //Starting Inventory Toggles
  Option StartingConsumables       = Option::Bool("Start with Consumables", { "Off",               "On" },                                                       { startWithConsumablesDesc });
  Option StartingMaxRupees         = Option::Bool("Start with Max Rupees",  { "Off",               "On" },                                                       { startWithMaxRupeesDesc });
  Option StartingInventoryToggle   = Option::U8("Inventory",                { "All Off",          "All On",           "Choose" },                                { "" });
  Option StartingNutCapacity       = Option::U8("Deku Nuts",                { "None",             "20 Deku Nuts",     "30 Deku Nuts",     "40 Deku Nuts" },      { "" });
  Option StartingOcarina           = Option::U8("Start With Ocarina",       { "Off",  "On" },                                                                    { ocarinasDesc }, OptionCategory::Setting, 1);
  Option StartingNotebook          = Option::U8("Bomber's Notebook",        { "Off",             "On"},                                                          { "" });
  Option StartingBombBag           = Option::U8("Bomb Bag",                 { "None",             "Bomb Bag 20",      "Bomb Bag 30",      "Bomb Bag 40" },       { "" });
  Option StartingBombchus          = Option::U8("Bombchus",                 { "Off",             "On" },                                                         { "" });
  Option StartingHookshot          = Option::U8("Hookshot",                 { "Off",             "On" },                                                         { "" });
  Option StartingBow               = Option::U8("Bow",                      { "None",             "Bow + Quiver 30",  "Bow + Quiver 40",  "Bow + Quiver 50" },   { "" });
  Option StartingFireArrows        = Option::U8("Fire Arrow",               { "Off",             "On" },                                                         { "" });
  Option StartingIceArrows         = Option::U8("Ice Arrow",                { "Off",             "On" },                                                         { "" });
  Option StartingLightArrows       = Option::U8("Light Arrow",              { "Off",             "On" },                                                         { "" });
  Option StartingLensOfTruth       = Option::U8("Lens of Truth",            { "Off",             "On" },                                                         { "" });
  Option StartingMagicBean         = Option::U8("Magic Beans",              { "Off",             "On" },                                                         { "" });
  Option StartingBottle1           = Option::U8("Bottle Slot 1",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle2           = Option::U8("Bottle Slot 2",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle3           = Option::U8("Bottle Slot 3",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle4           = Option::U8("Bottle Slot 4",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle5           = Option::U8("Bottle Slot 5",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle6           = Option::U8("Bottle Slot 6",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingBottle7           = Option::U8("Bottle Slot 7",            bottleOptions,                                                                       { "" }, OptionCategory::Setting, (u8)StartingBottleSetting::STARTINGBOTTLE_NONE);
  Option StartingSongsToggle       = Option::U8("Ocarina Songs",            { "All Off",          "All On",           "Choose" },                                { "" });
  Option StartingOathToOrder       = Option::U8("Oath To Order",            { "Off",             "On" },                                                         { "" });
  Option StartingEponasSong        = Option::U8("Epona's Song",             { "Off",             "On" },                                                         { "" });
  Option StartingSongOfStorms      = Option::U8("Song of Storms",           { "Off",             "On" },                                                         { "" });
  Option StartingSonataOfAwakening = Option::U8("Sonata of Awakening",      { "Off",             "On" },                                                         { "" });
  Option StartingGoronsLullaby     = Option::U8("Gorons Lullaby",           { "None",             "Intro", "Full" },                                             { "" });
  Option StartingNewWaveBossaNova  = Option::U8("New Wave Bossa Nova",      { "Off",             "On" },                                                         { "" });
  Option StartingElegyOfEmptiness  = Option::U8("Elegy of Emptiness",       { "Off",             "On" },                                                         { "" });
  Option StartingSongOfHealing     = Option::U8("Song of Healing",          { "Off",             "On" },                                                         { "" }, OptionCategory::Setting);
  Option StartingSongOfSoaring     = Option::U8("Song of Soaring",          { "Off",             "On" },                                                         { "" });
  Option StartingSongOfTime        = Option::U8("Start With Song of Time",  { "Off",             "On" },                                                         { songTimeRandom, songTimeVanilla }, OptionCategory::Setting, 1);
//Option StartingGoronIntro        = Option::U8("Goron Lullaby Intro",      { "Off",             "Lullaby Intro" },                                              { "" });
  Option StartingUpgradesToggle    = Option::U8("Equipment & Upgrades",     { "All Off",          "All On",           "Choose" },                                { "" });
  Option StartingKokiriSword       = Option::U8("Starting Sword",           { "Kokiri Sword",     "Razor Sword", "Gilded Sword", "None" },                       { startingSwordKokiriDesc, startingSwordRazorDesc, startingSwordGildedDesc, startingSwordNoneDesc }, OptionCategory::Setting, (u8)StartingSwordSetting::STARTINGSWORD_KOKIRI);//1U = StartingSwordSetting::STARTINGSWORD_KOKIRI
  Option StartingGreatFairySword   = Option::U8("Great Fairy Sword",        { "Off",             "On" },                                                         { "" });
  Option StartingShield            = Option::U8("Starting Shield",          { "Hero's Shield",    "Mirror Shield", "None" },                                     { startingShieldHerosDesc, startingShieldMirrorDesc, startingShieldNoneDesc }, OptionCategory::Setting, (u8)StartingSheildSetting::STARTINGSHIELD_HERO);//1U = StartingShieldSetting::STARTINGSHIELD_HERO
  Option StartingWallet            = Option::U8("Wallet Upgrade",           { "None",          "Adult's Wallet",   "Giant's Wallet"/*,  "Tycoon's Wallet"*/ },   { "" }, OptionCategory::Setting, (u8)StartingWalletSetting::STARTINGWALLET_NONE);
  Option StartingHealth            = Option::U8("Health",                   healthOptions,                                                                       { "" });
  Option StartingMagicMeter        = Option::U8("Magic Meter",              { "None",             "Single Magic",     "Double Magic" },                          { "" });
  Option StartingDoubleDefense     = Option::U8("Double Defense",           { "Off",             "On" },                                                         { "" });
  Option StartingQuestToggle       = Option::U8("Quest Items",              { "All Off",          "All On",           "Choose" },                                { "" });
  Option StartingOdolwaRemains     = Option::U8("Odolwa's Remains",         { "Off",             "On" },                                                         { "" });
  Option StartingGohtRemains       = Option::U8("Goht's Remains",           { "Off",             "On" },                                                         { "" });
  Option StartingGyorgRemains      = Option::U8("Gyorg's Remains",          { "Off",             "On" },                                                         { "" });
  Option StartingTwinmoldRemains   = Option::U8("Twinmold's Remains",       { "Off",             "On" },                                                         { "" });
  Option StartingSwampToken        = Option::U8("Swamp Skulltula Tokens",   {/*Options 0-30 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  Option StartingOceanToken        = Option::U8("Ocean Skulltula Tokens",   {/*Options 0-30 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  Option StartingWoodfallStrays    = Option::U8("Woodfall Strays",          {/*Options 0-15 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  Option StartingSnowheadStrays    = Option::U8("Snowhead Strays",          {/*Options 0-15 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  Option StartingGreatBayStrays    = Option::U8("Great Bay Strays",         {/*Options 0-15 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  Option StartingStoneTowerStrays  = Option::U8("Stone Tower Strays",       {/*Options 0-15 defined in InitSettings()*/ },                                       { "" }, OptionCategory::Setting, 0);
  //Starting Masks 
  Option StartingMaskToggle        = Option::U8("Masks",                    { "All Off",          "All On",           "Choose" },                                { "" });
  Option StartingDekuMask          = Option::U8("Deku Mask",                { "Off",             "On" },                                                         { "" });
  Option StartingGoronMask         = Option::U8("Goron Mask",               { "Off",             "On" },                                                         { "" });
  Option StartingZoraMask          = Option::U8("Zora Mask",                { "Off",             "On" },                                                         { "" });
  Option StartingBunnyHood         = Option::U8("Bunny Hood",               { "Off",             "On" },                                                         { "" });
  Option StartingKeatonMask        = Option::U8("Keaton Mask",              { "Off",             "On" },                                                         { "" });
  Option StartingPostmanHat        = Option::U8("Postman's Hat",            { "Off",             "On" },                                                         { "" });
  Option StartingAllNightMask      = Option::U8("All-Night Mask",           { "Off",             "On" },                                                         { "" });
  Option StartingBlastMask         = Option::U8("Blast Mask",               { "Off",             "On" },                                                         { "" });
  Option StartingStoneMask         = Option::U8("Stone Mask",               { "Off",             "On" },                                                         { "" });
  Option StartingGreatFairyMask    = Option::U8("Great Fairys Mask",        { "Off",             "On" },                                                         { "" });
  Option StartingBremenMask        = Option::U8("Bremen Mask",              { "Off",             "On" },                                                         { "" });
  Option StartingDonGeroMask       = Option::U8("Don Gero's Mask",          { "Off",             "On" },                                                         { "" });
  Option StartingMaskOfScents      = Option::U8("Mask of Scents",           { "Off",             "On" },                                                         { "" });
  Option StartingRomanisMask       = Option::U8("Romani's Mask",            { "Off",             "On" },                                                         { "" });
  Option StartingCircusLeaderMask  = Option::U8("Circus Leader's Mask",     { "Off",             "On" },                                                         { "" });
  Option StartingKafeiMask         = Option::U8("Kafei Mask",               { "Off",             "On" },                                                         { "" });
  Option StartingCouplesMask       = Option::U8("Couples Mask",             { "Off",             "On" },                                                         { "" });
  Option StartingKamarosMask       = Option::U8("Kamaro's Mask",            { "Off",             "On" },                                                         { "" });
  Option StartingGibdosMask        = Option::U8("Gibdos Mask",              { "Off",             "On" },                                                         { "" });
  Option StartingGaroMask          = Option::U8("Garo Mask",                { "Off",             "On"},                                                          { "" });
  Option StartingCaptainsHat       = Option::U8("Captain's Mask",           { "Off",             "On" },                                                         { "" });
  Option StartingGiantsMask        = Option::U8("Giants Mask",              { "Off",             "On" },                                                         { "" });
  Option StartingFierceDeityMask   = Option::U8("Fierce Deity Mask",        { "Off",             "On" },                                                         { "" });
  Option StartingMaskOfTruth       = Option::U8("Mask of Truth",            { "Off",             "On" },                                                         { "" });
  Option StartingStickCapacity     = Option::U8("Stick Capacity",           { "None", "10 Sticks", "20 Sticks", "30 Sticks" },                                   { "" });
  Option StartingPictographBox     = Option::U8("Pictograph Box",           { "Off",             "On" },                                                         { "" });
  Option StartingPowderKeg         = Option::U8("Powder Keg",               { "Off",             "On" },                                                         { "" });
  //Option StartingRazorSword = Option::U8(" Razor Sword", { "Off", "R. Sword" }, { "" });
  //Option StartingGildedSword = Option::U8(" Gilded Sword", { "Off", "G. Sword" }, { "" });
//  Option StartingInvertedSong = Option::U8("  Inverted Song of Time", { "Off",             "I. Song of Time" }, { "" });
//  Option StartingDoubleSong = Option::U8("  Song of Double Time", { "Off",             "Song of D. Time" }, { "" });
//  Option StartingSongOfTime = Option::U8("  Song of Time", { "Off",             "Song of Time" }, { "" });
  
  std::vector<Option*> startingInventoryOptions = {
	  &StartingConsumables,
    &StartingMaxRupees,
    &StartingStickCapacity,
    &StartingNutCapacity,
  };
  std::vector<Option*> startingInventoryInventory = {
    //&StartingOcarina,
    &StartingNotebook,
    &StartingBombBag,
    &StartingBombchus,
    &StartingHookshot,
    &StartingBow,
    &StartingFireArrows,
    &StartingIceArrows,
    &StartingLightArrows,
    &StartingLensOfTruth,
    &StartingMagicBean,
    &StartingPictographBox,
    &StartingPowderKeg,
    &StartingGreatFairySword,
    &StartingBottle1,
    &StartingBottle2,
    &StartingBottle3,
    &StartingBottle4,
    &StartingBottle5,
    &StartingBottle6,
    &StartingBottle7,
  };

  std::vector<Option*> startingInventoryMasks = {
    &StartingDekuMask,
    &StartingGoronMask,
    &StartingZoraMask,
    &StartingBunnyHood,
    &StartingKeatonMask,
    &StartingPostmanHat,
    &StartingAllNightMask,
    &StartingBlastMask,
    &StartingStoneMask,
    &StartingGreatFairyMask,
    &StartingBremenMask,
    &StartingDonGeroMask,
    &StartingMaskOfScents,
    &StartingRomanisMask,
    &StartingCircusLeaderMask,
    &StartingKafeiMask,
    &StartingCouplesMask,
    &StartingKamarosMask,
    &StartingGibdosMask,
    &StartingGaroMask,
    &StartingCaptainsHat,
    &StartingGiantsMask,
    &StartingFierceDeityMask,
    &StartingMaskOfTruth,
  };

  std::vector<Option*> startingInventorySongs = {
    //&StartingSongOfTime,
    &StartingOathToOrder,
    &StartingEponasSong,
    &StartingSongOfStorms,
    &StartingSonataOfAwakening,
    &StartingGoronsLullaby,
    &StartingNewWaveBossaNova,
    &StartingElegyOfEmptiness,
    &StartingSongOfHealing,
    &StartingSongOfSoaring,
  };

  std::vector<Option*> startingInventoryUpgrades = {
    //&StartingKokiriSword,
    //&StartingShield,
    &StartingWallet,
    &StartingHealth,
    &StartingMagicMeter,
    &StartingDoubleDefense,
  };

  std::vector<Option*> startingInventoryRemains = {
    &StartingOdolwaRemains,
    &StartingGohtRemains,
    &StartingGyorgRemains,
    &StartingTwinmoldRemains,
  };

  std::vector<Option*> startingInventoryTokensFairys = {
	  &StartingSwampToken,
    &StartingOceanToken,
    &StartingWoodfallStrays,
    &StartingSnowheadStrays,
    &StartingGreatBayStrays,
    &StartingStoneTowerStrays,
  };

  //Excluded Locations (Individual definitions made in ItemLocation class)
  std::vector<std::vector<Option*>> excludeLocationsOptionsVector(SPOILER_COLLECTION_GROUP_COUNT);
  Menu excludeClockTower = Menu::SubMenu("Clock Tower", &excludeLocationsOptionsVector[GROUP_INSIDE_CLOCKTOWER]);
  Menu excludeSClockTown = Menu::SubMenu("South Clock Town", &excludeLocationsOptionsVector[GROUP_S_CLOCK_TOWN]);
  Menu excludeLaundryPool = Menu::SubMenu("Laundry Pool", &excludeLocationsOptionsVector[GROUP_LAUNDRY_POOL]);
  Menu excludeEClockTown = Menu::SubMenu("East Clock Town", &excludeLocationsOptionsVector[GROUP_E_CLOCK_TOWN]);
  Menu excludeStockpotinn = Menu::SubMenu("Stockpotinn", &excludeLocationsOptionsVector[GROUP_STOCKPOTINN]);
  Menu excludeWClockTown = Menu::SubMenu("West Clock Town", &excludeLocationsOptionsVector[GROUP_W_CLOCK_TOWN]);
  Menu excludeNClockTown = Menu::SubMenu("North Clock Town", &excludeLocationsOptionsVector[GROUP_N_CLOCK_TOWN]);
  Menu excludeTerminaField = Menu::SubMenu("Termina Field", &excludeLocationsOptionsVector[GROUP_TERMINA_FIELD]);
  Menu excludeSouthernSwamp = Menu::SubMenu("Southern Swamp", &excludeLocationsOptionsVector[GROUP_SOUTHERN_SWAMP]);
  Menu excludeDekuPalace = Menu::SubMenu("Deku Palace", &excludeLocationsOptionsVector[GROUP_DEKU_PALACE]);
  Menu excludeWoodfall = Menu::SubMenu("Woodfall", &excludeLocationsOptionsVector [GROUP_WOODFALL]);
  Menu excludeSnowhead = Menu::SubMenu("Snowhead", &excludeLocationsOptionsVector[GROUP_SNOWHEAD]);
  Menu excludeMountainVillage = Menu::SubMenu("Mountain Village", &excludeLocationsOptionsVector[GROUP_MOUNTAIN_VILLAGE]);
  Menu excludeTwinIslands = Menu::SubMenu("Twin Islands", &excludeLocationsOptionsVector[GROUP_TWIN_ISLANDS]);
  Menu excludeGoronVillage = Menu::SubMenu("Goron Village", &excludeLocationsOptionsVector[GROUP_GORON_VILLAGE]);
  Menu excludeMilkRoad = Menu::SubMenu("Milk Road", &excludeLocationsOptionsVector[GROUP_MILK_ROAD]);
  Menu excludeRomaniRanch = Menu::SubMenu("Romani Ranch", &excludeLocationsOptionsVector[GROUP_ROMANI_RANCH]);
  Menu excludeGreatBayCoast = Menu::SubMenu("Great Bay Coast", &excludeLocationsOptionsVector[GROUP_GREAT_BAY_COAST]);
  Menu excludePinnacleRock = Menu::SubMenu("Pinnacle Rock", &excludeLocationsOptionsVector[GROUP_PINNACLE_ROCK]);
  Menu excludeZoraCape = Menu::SubMenu("Zora Cape", &excludeLocationsOptionsVector[GROUP_ZORA_CAPE]);
  Menu excludeZoraHall = Menu::SubMenu("Zora Hall", &excludeLocationsOptionsVector[GROUP_ZORA_HALL]);
  Menu excludeIkanaCanyon = Menu::SubMenu("Ikana Canyon", &excludeLocationsOptionsVector[GROUP_IKANA_CANYON]);
  Menu excludeIkanaGraveyard = Menu::SubMenu("Ikana Graveyard", &excludeLocationsOptionsVector[GROUP_IKANA_GRAVEYARD]);
  Menu excludeStoneTower = Menu::SubMenu("Stone Tower", &excludeLocationsOptionsVector[GROUP_STONE_TOWER]);
  Menu excludeDungeonWoodfallTemple = Menu::SubMenu("Woodfall Temple", &excludeLocationsOptionsVector[GROUP_DUNGEON_WOODFALL_TEMPLE]);
  Menu excludeDungeonSnowheadTemple = Menu::SubMenu("Snowhead Temple", &excludeLocationsOptionsVector[GROUP_DUNGEON_SNOWHEAD_TEMPLE]);
  Menu excludeDungeonGreatBay = Menu::SubMenu("Great Bay Temple", &excludeLocationsOptionsVector[GROUP_DUNGEON_GREAT_BAY]);
  Menu excludeDungeonStoneTower = Menu::SubMenu("Stone Tower Temple", &excludeLocationsOptionsVector[GROUP_DUNGEON_STONE_TOWER]);
  Menu excludeDungeonPirateFortress = Menu::SubMenu("Pirate Fortress", &excludeLocationsOptionsVector[GROUP_DUNGEON_PIRATE_FORTRESS]);
  Menu excludeDungeonBeneathTheWell = Menu::SubMenu("Beneath the Well", &excludeLocationsOptionsVector[GROUP_DUNGEON_BENEATH_THE_WELL]);
  Menu excludeDungeonIkanaCastle = Menu::SubMenu("Ikana Castle", &excludeLocationsOptionsVector[GROUP_DUNGEON_IKANA_CASTLE]);
  Menu excludeDungeonSecretShrine = Menu::SubMenu("Secret Shrine", &excludeLocationsOptionsVector[GROUP_DUNGEON_SECRET_SHRINE]);
  Menu excludeDungeonTheMoon = Menu::SubMenu("The Moon", &excludeLocationsOptionsVector[GROUP_DUNGEON_THE_MOON]);
  Menu excludeSwampSkulltulaHouse = Menu::SubMenu("Swamp Skulltula House", &excludeLocationsOptionsVector[GROUP_SWAMP_SKULLTULA_HOUSE]);
  Menu excludeOceanSkulltulaHouse = Menu::SubMenu("Ocean Skulltula House", &excludeLocationsOptionsVector[GROUP_OCEAN_SKULLTULA_HOUSE]);
  std::vector<Menu*> excludeLocationsMenu = {
    &excludeClockTower,
    &excludeSClockTown,
    &excludeLaundryPool,
    &excludeEClockTown,
    &excludeStockpotinn,
    &excludeWClockTown,
    &excludeNClockTown,
    &excludeTerminaField,
    &excludeSouthernSwamp,
    &excludeDekuPalace,
    &excludeWoodfall,
    &excludeSnowhead,
    &excludeMountainVillage,
    &excludeTwinIslands,
    &excludeGoronVillage,
    &excludeMilkRoad,
    &excludeRomaniRanch,
    &excludeGreatBayCoast,
    &excludePinnacleRock,
    &excludeZoraCape,
    &excludeZoraHall,
    &excludeIkanaCanyon,
    &excludeIkanaGraveyard,
    &excludeStoneTower,
    &excludeDungeonWoodfallTemple,
    &excludeDungeonSnowheadTemple,
    &excludeDungeonGreatBay,
    &excludeDungeonStoneTower,
    &excludeDungeonPirateFortress,
    &excludeDungeonBeneathTheWell,
    &excludeDungeonIkanaCastle,
    &excludeDungeonSecretShrine,
    &excludeDungeonTheMoon,
    &excludeSwampSkulltulaHouse,
    &excludeOceanSkulltulaHouse,
  };

  //Overworld Shuffle Settings
  Option ShuffleMainInventory   = Option::Bool("Shuffle Main Inventory",{"Off", "On"},                                       {shuffleMainInventoryDesc},                                             OptionCategory::Toggle,   1);
  Option ShuffleKokiriSword     = Option::Bool("Shuffle Kokiri Sword",  {"Off", "On"},                                       {kokiriSwordDesc});
  Option ShuffleStartingShield  = Option::Bool("Starting Shield",       {"Off", "On"},                                       {shuffleStartShield});
  Option ShuffleMasks           = Option::Bool("Shuffle Masks",         {"Off", "On"},                                       {shuffleMasksVanilla, shuffleMasksRandom},                              OptionCategory::Toggle,   1);
  Option ShuffleTransformation  = Option::Bool("Shuffle Transformation",{"Off", "On"},                                       {shuffleTransformationDesc},                                            OptionCategory::Toggle, 1);
  Option ShufflePiecesOfHeart   = Option::Bool("Shuffle Piece of Heart",{"Off", "On"},                                       {shufflePiecesOfHeartDesc },                                            OptionCategory::Toggle,   1);
  Option ShuffleSongs           = Option::U8  ("Shuffle Songs",         {"No", "Song Locations", "Anywhere"},                {songsVanilla, songsSongLocations, songsAllLocations},                  OptionCategory::Setting,  0);
  Option ShuffleSoaring         = Option::Bool("Shuffle Song of Soaring",{"Off", "On"},                                      {shuffleSoaringVanilla, shuffleSoaringRandom},                          OptionCategory::Setting,   0);
  Option ShuffleSongOfTime      = Option::Bool("Shuffle Song of Time",  {"Off", "On"},                                       {songTimeVanilla, songTimeRandom},                                      OptionCategory::Setting,   0);
  Option Shopsanity             = Option::Bool("Shopsanity",            {"Off", "On"},                                       {shopsOff, shopsOn},                                                    OptionCategory::Setting,  0);
  Option ShopsanityPrices       = Option::Bool("Shopsanity Prices",     {"Random", "Affordable"},                            {shopPricesRandom, shopPricesAffordable},                               OptionCategory::Setting,  0);
  Option Tokensanity            = Option::Bool("Tokensanity",           {"Off", "On"},                                       {tokensOff, tokensAllTokens},                                           OptionCategory::Setting,  0);
  Option Scrubsanity            = Option::Bool("Shuffle Scrub Purchases",{"Off", "On"},                                      {scrubsOff, scrubsOn},                                                  OptionCategory::Setting,   0);
  Option ShuffleMerchants       = Option::Bool("Shuffle Scrub Trades",  {"Off", "On"},                                       {shuffleMerchantsDesc});
  Option ShuffleTradeItems      = Option::Bool("Shuffle Anju and Kafei",{"Off", "On"},                                       {shuffleTradeItemsDesc});
  Option ShuffleGFRewards       = Option::U8  ("Shuffle Fairy Rewards", {"No", "Great Fairies", "Anywhere" },                {shuffleGFVanilla, shuffleGFSelf, shuffleGFAnywhere},                   OptionCategory::Setting, (u8)GreatFairyRewardShuffleSetting::GFREWARDSHUFFLE_VANILLA);
  Option ShuffleCows            = Option::Bool("Shuffle Cows",          {"Off", "On"},                                       {shuffleCowsDesc});
  Option ShuffleOcarinas        = Option::Bool("Shuffle Ocarina",       {"Off", "On"},                                       {ocarinasDesc},                                                         OptionCategory::Toggle, 0);
  Option ShuffleTingleMaps      = Option::Bool("Shuffle Tingle Maps",   {"Off", "On"},                                       {shuffleTingleMapsDesc});
  Option ShuffleMagicBeans      = Option::Bool("Shuffle Magic Beans",   {"Off", "On"},                                       {magicBeansDesc});
  Option ShuffleBombersNotebook = Option::Bool("Shuffle Notebook",      {"Off", "On"},                                       {shuffleBombersNotebookDesc});
  Option ShuffleMoonItems       = Option::Bool("Shuffle Moon Items",    {"Off", "On"},                                       {shuffleMoonItemsDesc});
  Option ShuffleFierceDeity     = Option::Bool("Shuffle Fierce Deity",  {"Off", "On"},                                       {shuffleFierceDeityDesc});
  Option ExtraMinigames         = Option::Bool("Extra Minigames",       {"Off", "On"},                                       {extraMinigamesDesc});
  Option ExtraChecks            = Option::Bool("Extra Checks",          {"Off", "On"},                                       {extraChecksDesc});

  //New Menus - Splitting options for smaller menus
  std::vector<Option*> shuffleMajorItems = {
    &ShuffleMainInventory,
    &ShuffleMasks,
    &ShuffleTransformation,
    &StartingKokiriSword,
    &StartingShield,
    &StartingOcarina,
    &ShufflePiecesOfHeart,
    &ShuffleSongs,
    &ShuffleSoaring,
    &StartingSongOfTime,
    &Tokensanity,
    &Shopsanity,
    &ShopsanityPrices,
    &ShuffleGFRewards,
  };

  std::vector<Option*> shuffleSideQuestItems = {
    &ShuffleMerchants,
    &ShuffleTradeItems,
    &ShuffleTingleMaps,
    &ShuffleBombersNotebook,
    &ShuffleCows,
    &ShuffleMagicBeans,
    &Scrubsanity,
    &ExtraMinigames,
    &ExtraChecks,
    &ShuffleMoonItems,
    &ShuffleFierceDeity,
  };

  //Shuffle Dungeon Items
  Option RandomizeDungeon       = Option::U8("Randomize Settings", { "No","Yes"},                                                                      { dungeonRandomize },                                                                                                            OptionCategory::Toggle);
  Option MapsAndCompasses       = Option::U8("Maps/Compasses",     { "Vanilla", "Start With", "Own Dungeon", "Any Dungeon", "Overworld", "Anywhere" }, { mapCompassVanilla, mapCompassStartWith, mapCompassOwnDungeon, mapCompassAnyDungeon, mapCompassOverworld, mapCompassAnywhere }, OptionCategory::Setting, (u8)MapsAndCompassesSetting::MAPSANDCOMPASSES_VANILLA);
  Option Keysanity              = Option::U8("Small Keys",         { "Vanilla", "Start With", "Own Dungeon", "Any Dungeon", "Overworld", "Anywhere" }, { smallKeyVanilla, smallKeyStartWith, smallKeyOwnDungeon, smallKeyAnyDungeon, smallKeyOverworld, smallKeyAnywhere },             OptionCategory::Setting, (u8)KeysanitySetting::KEYSANITY_VANILLA);
  Option BossKeysanity          = Option::U8("Boss Keys",          { "Vanilla", "Start With", "Own Dungeon", "Any Dungeon", "Overworld", "Anywhere" }, { bossKeyVanilla, bossKeyStartWith, bossKeyOwnDungeon, bossKeyAnyDungeon, bossKeyOverworld, bossKeyAnywhere },                   OptionCategory::Setting, (u8)BossKeysanitySetting::BOSSKEYSANITY_VANILLA);
  Option StrayFairysanity       = Option::U8("Stray Fairies",      { "Vanilla", "Start With", "Own Dungeon", "Any Dungeon", "Overworld", "Anywhere" }, { fairyVanilla, fairyStartWith, fairyOwnDungeon, fairyAnyDungeon, fairyOverworld, fairyAnywhere },                               OptionCategory::Setting, (u8)StrayFairySanitySetting::STRAYFAIRYSANITY_VANILLA);
  Option ShuffleRewards         = Option::U8("Dungeon Rewards",    { "Vanilla", "Any Dungeon", "Overworld", "Anywhere" },                              { shuffleRewardsEndOfDungeon, shuffleRewardsAnyDungeon, shuffleRewardsOverworld, shuffleRewardsAnywhere });
  Option ShuffleHeartContainers = Option::Bool("Heart Containers", { "Vanilla", "Random"},                                                             { shuffleHeartContainersDesc }, OptionCategory::Toggle, 1);
  Option MoonRemainsRequired    = Option::U8("Moon Requirements",  {"Vanilla", "3", "2", "1", "0"},                                                    { MoonRemainsRequiredDesc },                                                                                                     OptionCategory::Setting);
  Option MajoraRemainsRequired  = Option::U8("Majora Requirements",{"Vanilla", "3", "2", "1", "0"},                                                    { MajoraRemainsRequiredDesc },                                                                                                   OptionCategory::Setting);
  Option ShuffleCTStray         = Option::Bool("Clock Town Stray Fairy", { "Vanilla", "Anywhere" },                                                    { shuffleCTStrayDesc });

  std::vector<Option*>dungeonSettingsOptions = {
    &RandomizeDungeon,
    &MapsAndCompasses,
    &Keysanity,
    &BossKeysanity,
    &StrayFairysanity,
    &ShuffleCTStray,
    &ShuffleRewards,
    &ShuffleHeartContainers,
    &MoonRemainsRequired,
    &MajoraRemainsRequired,
  };

  //Item Pool Settings 
  Option ItemPoolValue          = Option::U8  ("Item Pool",             {"Plentiful", "Balanced", "Scarce", "Minimal" },    {itemPoolPlentiful, itemPoolBalanced, itemPoolScarce, itemPoolMinimal },      OptionCategory::Setting, (u8)ItemPoolSetting::ITEMPOOL_BALANCED);
  Option RemoveDoubleDefense    = Option::Bool("Remove Double Defense", {"Off", "On"},                                      {removeDDDesc});
  std::vector<Option*>itemPoolSettingsOptions = {
      &ItemPoolValue,
      &RemoveDoubleDefense,
  };

  Option GossipStoneHints     = Option::U8("Gossip Stone Hints",       { "No Hints", "Need Nothing", "Mask of Truth" },     { gossipStonesHintsDesc },                                                     OptionCategory::Setting, (u8)GossipStoneHintsSetting::HINTS_NEED_NOTHING);
  Option ClearerHints         = Option::Bool("  Clearer Hints",        { "Off", "On" },                                     { clearerHintsDesc });
  Option HintDistribution     = Option::U8("  Hint Distribution",      { "Useless", "Balanced", "Strong", "Very Strong" },  { uselessHintsDesc, balancedHintsDesc, strongHintsDesc, veryStrongHintsDesc }, OptionCategory::Setting,   1); // Balanced
  Option DamageMultiplier     = Option::U8("Damage Multiplier",        { "x1/2", "x1", "x2", "x4", "x8", "x16", "OHKO"},    {damageMultiDesc},                                                             OptionCategory::Setting,   (u8)DamageMultiplierSetting::DAMAGEMULTIPLIER_DEFAULT);
  Option ChestAnimations      = Option::Bool("Chest Animations",       { "Always Fast", "Match Contents"},                  {chestAnimDesc});
  Option ChestSize            = Option::Bool("Chest Size and Color",   { "Vanilla", "Match Contents"},                      {chestSizeDesc});
  Option ChangeOverworldItems = Option::Bool("Change Overworld Items", { "Vanilla", "Match Contents" },                     { changeOverworldItemsDesc });
  //Option MenuOpeningButton    = Option::U8("Open Info Menu with",      { "Select","Start","D-Pad Up","D-Pad Down","D-Pad Right","D-Pad Left", }, { menuButtonDesc });
  Option RandomTrapDmg        = Option::U8("Random Trap Damage",       { "Off", "Basic", "Advanced" },                      { randomTrapDmgDesc, basicTrapDmgDesc, advancedTrapDmgDesc });
  Option RsDurability         = Option::U8("Razor Sword Durability",   { "Vanilla", "Infinite" },                           { rsDurabilityVanilla, rsDurabilityInf});
  Option IceTrapValue         = Option::U8("Ice Traps",                { "None", "Extra", "Mayhem", "Onslaught" },          { iceTrapsOff, iceTrapsExtra, iceTrapsMayhem, iceTrapsOnslaught },             OptionCategory::Setting, (u8)IceTrapSetting::ICETRAPS_OFF);
  Option CompassShowWoTH      = Option::Bool("Compasses Show WotH",    {"Off", "On"},                                       { compassShowWotHDesc});
  Option SkipBombersMinigame  = Option::Bool("Skip Bombers' Minigame", {"Off", "On"},                                       { skipBombersMinigameDesc});
  Option IceTrapTypes         = Option::Bool("Extra Ice Trap Types",   { "Off", "On" },                                     { iceTrapTypesDesc });

  Option EntranceSettingsRow = Option::SubMenu("Entrance Settings", entranceSettingsDesc, &entranceSettings);

  std::vector<Option*>otherSettingsOptions = {
      &EntranceSettingsRow,
      &IceTrapValue,
      &IceTrapTypes,
      &SkipBombersMinigame,
      //&RandomTrapDmg,
      &GossipStoneHints,
      &ClearerHints,
      &HintDistribution,
      &CompassShowWoTH,
      &DamageMultiplier,
      &ChestAnimations,
      &ChestSize,
      //&ChangeOverworldItems,
      //&MenuOpeningButton,
      //&RsDurability,
  };
  
  /*COMFORT*/

  Option BlastMaskCooldown      = Option::U8("Blast Mask Cooldown",        {"Default", "Short", "Very Short", "Instant"},                        { blastDefault, blastShort, blastVeryShort, blastInstant });
  Option UnderwaterOcarina      = Option::Bool("Underwater Ocarina",       { "Off","On" },                                                       { underwaterOcarinaDesc },                                                         OptionCategory::Toggle);
  Option FierceDeityAnywhere    = Option::Bool("Fierce Deity Anywhere",    { "Off","On" },                                                       { fierceDeityAnywhereDesc });
  Option ProgressiveGildedSword = Option::Bool("Progressive Gilded Sword", { "Off", "On" },                                                      { progressiveGildedSwordDesc });
  Option StartingSpin           = Option::Bool("Starting Spin",            { "Vanilla", "Upgraded" },                                            { startingSpinDesc });
  Option AmmoDrops              = Option::U8("Ammo Drops",                 { "Off", "On" },                                                      { ammoDropDesc });
  Option HeartDropRefills       = Option::U8("Heart Drops",                { "Off", "On" },                                                      { heartDropDesc });
  Option BombchusInLogic        = Option::U8("Bombchus In Logic",          { "Off", "On" },                                                      { bombchuInLogicDesc });
  Option FastMasks              = Option::Bool("Fast Mask Transform",      {"Off", "On"},                                                        { fastMaskDesc },             OptionCategory::Toggle, 1);
  Option NotebookAnimations     = Option::Bool("Fast Notebook",            {"Off", "On"},                                                        { disableBotebookAnimation }, OptionCategory::Toggle, 1);

  // In-game options written into CommonDataSub1 when a new file is created. Index 0 is
  // "Vanilla" throughout, which leaves the game's own default in place -- only the Adjust
  // Volume encoding (0 Lower / 1 Normal / 2 Higher) is confirmed against the save data, so the
  // rest are opt-in rather than applied silently.  
  Option IngameLTargeting        = Option::U8("L-Targeting",             {"Vanilla", "Switch", "Hold"},                                          {ingameLTargetingDesc});
  Option IngameFirstPersonCamera = Option::U8("First Person Camera",     {"Vanilla", "Normal", "Invert Y Axis", "Invert X Axis", "Invert Both"}, {ingameFirstPersonCameraDesc});
  Option IngameFreeCamera        = Option::U8("Free Camera",             {"Vanilla", "Normal", "Invert Y Axis", "Invert X Axis", "Invert Both"}, {ingameFreeCameraDesc});
  Option IngameMotionControls    = Option::U8("Motion Controls",         {"Vanilla", "Enabled", "Disabled"},                                     {ingameMotionControlsDesc});
  Option IngameSwimmingControls  = Option::U8("Swimming Controls",       {"Vanilla", "Normal", "Invert Y Axis"},                                 {ingameSwimmingControlsDesc});
  Option IngameAdjustVolume      = Option::U8("Adjust Volume",           {"Vanilla", "Lower", "Normal", "Higher"},                               {ingameAdjustVolumeDesc});
  Option IngameMuteSound         = Option::Bool("Mute Sound Effects",    {"Off", "On"},                                                          {ingameMuteSoundDesc});
  Option IngameMuteBGM           = Option::Bool("Mute Background Music", {"Off", "On"},                                                          {ingameMuteBGMDesc});
  Option IngameFastSongs         = Option::U8("Fast Ocarina Songs",      {"Don't Skip", "Skip (No Audio)", "Skip (W/ Audio)"},                   {ingameFastSongsDesc});
  Option ShuffleMusic            = Option::U8("Shuffle Music",           {"None", "BGM", "Fanfares", "All"},                                     {musicRandoDesc});
  Option IngameShuffleSFX        = Option::U8("Shuffle Sound Effects",   {"None", "Categorical", "Chaos", "Link Only"},                          {ingameShuffleSFXDesc});
  Option IngameShuffleFootsteps  = Option::Bool("Shuffle Footsteps",  {"Off", "On"},                                                             {ingameShuffleFootstepsDesc});
  Option IngameShuffleLinkVoice  = Option::Bool("Shuffle Link's Voice", {"Off", "On"},                                                           {ingameShuffleLinkVoiceDesc});
  Option IngameCameraSpeed       = Option::U8("Camera Speed",            {cameraSpeedOptions},                                                   {ingameCameraSpeedDesc}, OptionCategory::Setting, 3);

  std::vector<Option*> ingameOptions = {
    &IngameLTargeting,
    &IngameFirstPersonCamera,
    &IngameFreeCamera,
    &IngameMotionControls,
    &IngameSwimmingControls,
    &IngameAdjustVolume,
    &IngameFastSongs,
    &IngameMuteSound,
    &IngameMuteBGM,
    &ShuffleMusic,
    &IngameShuffleSFX,
    &IngameShuffleFootsteps,
    &IngameShuffleLinkVoice,
    &IngameCameraSpeed,
  };

  std::vector<Option*> comfortOptions = {
     
     &BlastMaskCooldown,
     &FastMasks,
     &NotebookAnimations,
     // &UnderwaterOcarina,
     &FierceDeityAnywhere,
     //&ProgressiveGildedSword,
     // &StartingSpin,
     // &AmmoDrops,
     // &HeartDropRefills,
     //&BombchusInLogic,
  };
 
  //Restoration Settings
  Option SkipMinigamePhases  = Option::Bool("Minigames repetitions",  {"Don't Skip", "Skip"},                                { skipMinigamePhasesDesc});
  Option FastLabFish         = Option::Bool("Fast Lab Fish",          { "Off", "On" },                                       { fastLabFishDesc });
  Option FastBank            = Option::Bool("Fast Bank Rewards",      { "Off", "On" },                                       { fastBankDesc });
  Option FastDogRace         = Option::Bool("Fast Dog Race",          { "Off", "On" },                                       { fastDogRaceDesc });
  Option GoodDampeRNG        = Option::Bool("Good Dampe RNG",         { "Off", "On" },                                       { goodDampeRNGDesc });
  Option IncreasePushSpeed   = Option::Bool("Increased Push Speed",   { "Off", "On" },                                       { increasePushSpeedDesc });
  Option FastArrowSwitch     = Option::Bool("Fast Arrow Switching",   { "Off", "On" },                                       { fastArrowSwitchDesc });
  //Option FastElegyStatues    = Option::Bool("Fast Elegy Statues",     { "Off", "On" },                                       { fastElegyStatuesDesc });
  Option SkipSongReplays     = Option::U8("Skip Song Replays",        { "Don't Skip", "Skip (No SFX)", "Skip (Keep SFX)" },  { skipSongReplaysDesc });
  Option SkipEponaRace       = Option::Bool("Skip Epona Race",        { "Off", "On" },                                       { skipEponaRaceDesc });
  Option OcarinaDive         = Option::Bool("Ocarina Dive",           { "Off", "On" },                                       { ocarinaDiveDesc });
  Option FastZoraSwim        = Option::Bool("Fast Zora Swimming",     { "Off", "On" },                                       { fastZoraSwimDesc },        OptionCategory::Toggle,  1);
  Option DpadTransform       = Option::Bool("DPad Transformation",    { "Off", "On" },                                       { dpadMaskDesc });
  Option DpadOcarina         = Option::Bool("DPad Ocarina",           { "Off", "On" },                                       { dpadOcarinaDesc });
  Option DpadArrows          = Option::Bool("Dpad Arrow Swap",        { "Off", "On" },                                       { dpadArrowDesc });
  Option TwinmoldRestoration = Option::Bool("Twinmold Restoration",   { "Off", "On" },                                       { twinmoldRestorationDesc }, OptionCategory::Toggle, 1);


  std::vector<Option *> restorationOptions = {
    //&SkipMinigamePhases,
    //&FastLabFish,
    //&FastBank,
    //&FastDogRace,
    //&GoodDampeRNG,
    //&IncreasePushSpeed,
    //&FastArrowSwitch,
    //&FastElegyStatues,
    &FastZoraSwim,
    &OcarinaDive,
    &DpadTransform,
    &DpadOcarina,
    &DpadArrows,
    &TwinmoldRestoration,
    //&SkipSongReplays,
  };

  //Cutscene Skips
  Option SkipHMSCutscenes     = Option::Bool("Skip HMS Cutscenes",  {"Off", "On"},     {skipHMSCutsceneDesc},     OptionCategory::Toggle, 1);
  Option SkipDarmaniCutscenes = Option::Bool("Skip Darmani Cutscenes",  {"Off", "On"}, {skipDarmaniCutsceneDesc}, OptionCategory::Toggle, 1);
  Option SkipMikauCutscenes   = Option::Bool("Skip Mikau Cutscenes",  {"Off", "On"},   {skipMikauCutsceneDesc},   OptionCategory::Toggle, 1);
  Option SkipGiantCutscenes   = Option::Bool("Skip Giants Cutscene", {"Off", "On"},    {skipGiantCutsceneDesc},   OptionCategory::Toggle, 1);
  Option SkipPirateCutscenes  = Option::Bool("Skip Pirate Cutscenes", {"Off", "On"},   {skipPirateCutsceneDesc},  OptionCategory::Toggle, 1);
  std::vector<Option *> cutsceneOptions = {
    &SkipHMSCutscenes,
    &SkipDarmaniCutscenes,
    &SkipMikauCutscenes,
    &SkipGiantCutscenes,
    &SkipPirateCutscenes,
  };

  /*TRIAL SKIPS*/
  Option OdolwaTrialSkip = Option::Bool("Odolwa Trial Skip", { "Off", "On" },     { odolwaTrialSkipDesc },   OptionCategory::Toggle, 1);
  Option GohtTrialSkip = Option::Bool("Goht Trial Skip", { "Off", "On" },         { gohtTrialSkipDesc },     OptionCategory::Toggle, 1);
  Option GyorgTrialSkip = Option::Bool("Gyorg Trial Skip", { "Off", "On" },       { gyorgTrialSkipDesc },    OptionCategory::Toggle, 1);
  Option TwinmoldTrialSkip = Option::Bool("Twinmold Trial Skip", { "Off", "On" }, { twinmoldTrialSkipDesc }, OptionCategory::Toggle, 1);

  std::vector<Option *> trialSkipOptions = {
      &OdolwaTrialSkip,
      &GohtTrialSkip,
      &GyorgTrialSkip,
      &TwinmoldTrialSkip,
  };

  /*Entrance Randomizer Stuff*/
  Option RandomEntranceSettings = Option::Bool("Random Entrance Settings", { "No", "Yes" }, { randomEntranceSettingsDesc });
  Option ShuffleDungeonEntrances = Option::Bool("Shuffle Dungeon Entrances", { "Off", "On" }, { shuffleDungeonEntrancesDesc });
  Option ShuffleBossEntrances = Option::Bool("Shuffle Boss Entrances", { "Off", "On" }, { shuffleBossEntrancesDesc });
  Option ShuffleInteriorEntrances = Option::U8("Shuffle Interior Entrances", { "Off", "Simple", "All" }, { interiorEntrancesOffDesc, interiorEntrancesSimpleDesc, interiorEntrancesAllDesc });
  Option ShuffleShopEntrances = Option::U8("Shuffle Shop Entrances", { "Off", "Themselves", "All Interiors" }, { shopEntrancesOffDesc, shopEntrancesThemselvesDesc, shopEntrancesInteriorsDesc });
  Option ShuffleFountainEntrances = Option::U8("Shuffle Fountain Entrances", { "Off", "Themselves", "All Interiors" }, { fountainEntrancesOffDesc, fntEntrancesSelfDesc, fntEntrancesIntDesc });
  Option ShuffleClockTowerEntrance = Option::Bool("Shuffle Clock Tower Door", { "Off", "On" }, { shuffleCTEntDesc });
  Option ShuffleGrottoEntrances = Option::Bool("Shuffle Grotto Entrances", { "Off", "On" }, { shuffleGrottoEntrancesDesc });
  Option ShuffleSpecialAreaEntrances = Option::Bool("Shuffle Special Areas", { "Off", "On" }, { shuffleSpecialAreaEntDesc });
  Option ShuffleMoonTrialEntrances = Option::U8("Shuffle Moon Trials", { "Off", "Themselves", "Special Areas" }, { moonTrialEntOffDesc, moonTrialEntSelfDesc, moonTrialEntSpclDesc });
  Option ShufflePirateRoomEntrances = Option::Bool("Shuffle Pirate Rooms", { "Off", "On" }, { shufflePirateRoomEntDesc });
  Option ShuffleOverworldEntrances = Option::Bool("Shuffle Overworld Entrances", { "Off", "On" }, { shuffleOverworldEntDesc });
  Option MixEntrancePools = Option::U8("Mix Entrance Pools", { "Off", "Indoors", "Everything" }, { mixEntPoolsOffDesc, mixEntPoolsIndoorsDesc, mixEntPoolsAllDesc });

  std::vector<Option*> entranceSettingsOptions = {
    &RandomEntranceSettings,
    &ShuffleDungeonEntrances,
    &ShuffleBossEntrances,
    &ShuffleInteriorEntrances,
    &ShuffleShopEntrances,
    &ShuffleFountainEntrances,
    &ShuffleClockTowerEntrance,
    &ShuffleGrottoEntrances,
    &ShuffleSpecialAreaEntrances,
    &ShuffleMoonTrialEntrances,
    &ShufflePirateRoomEntrances,
    &ShuffleOverworldEntrances,
    &MixEntrancePools,
  };

  /*COSMETICS*/

  static std::vector<std::string> TunicOptions(bool sameAsHuman) {
    std::vector<std::string> options = {
      std::string(RANDOM_CHOICE_STR),
      std::string(RANDOM_COLOR_STR),
      std::string(CUSTOM_COLOR_STR),
    };
    for (std::string_view name : tunicColorNames) {
      options.emplace_back(name);
    }
    // Last, so the random and custom choices keep their indexes.
    if (sameAsHuman) {
      options.emplace_back(SAME_AS_HUMAN_STR);
    }
    return options;
  }

  static std::vector<std::string_view> TunicDescriptions(bool sameAsHuman) {
    std::vector<std::string_view> descriptions = {RANDOM_CHOICE_DESC, RANDOM_COLOR_DESC, CUSTOM_COLOR_DESC};
    for (size_t i = 0; i < tunicColorNames.size(); i++) {
      descriptions.push_back("The tunic color for this form, unless changed\nin game from the menu.");
    }
    if (sameAsHuman) {
      descriptions.push_back(SAME_AS_HUMAN_DESC);
    }
    return descriptions;
  }

  constexpr u8 TUNIC_KOKIRI_GREEN = NON_COLOR_COUNT;
  constexpr u8 TUNIC_SAME_AS_HUMAN = NON_COLOR_COUNT + std::tuple_size_v<decltype(tunicColorNames)>;

  Option CustomTunicColors = Option::Bool("Custom Tunic Colors", {"Off", "On"}, {""}, OptionCategory::Cosmetic);
  Option HumanTunicColor   = Option::U8("   Human Tunic", TunicOptions(false), TunicDescriptions(false),
                                        OptionCategory::Cosmetic, TUNIC_KOKIRI_GREEN);
  Option DekuTunicColor    = Option::U8("   Deku Tunic",  TunicOptions(true),  TunicDescriptions(true),
                                        OptionCategory::Cosmetic, TUNIC_SAME_AS_HUMAN);
  Option GoronTunicColor   = Option::U8("   Goron Tunic", TunicOptions(true),  TunicDescriptions(true),
                                        OptionCategory::Cosmetic, TUNIC_SAME_AS_HUMAN);
  Option ZoraTunicColor    = Option::U8("   Zora Tunic",  TunicOptions(true),  TunicDescriptions(true),
                                        OptionCategory::Cosmetic, TUNIC_SAME_AS_HUMAN);
  // In the patch's TunicForm order.
  static std::array<Option*, 4> tunicColorOptions = {&HumanTunicColor, &DekuTunicColor, &GoronTunicColor,
                                                     &ZoraTunicColor};
  static std::array<std::string, 4> finalTunicColors;

  Option ColoredKeys =     Option::Bool("Colored Small Keys", {"Off", "On"}, {coloredKeysDesc},      OptionCategory::Cosmetic, 1);
  Option ColoredBossKeys = Option::Bool("Colored Boss Keys",  {"Off", "On"}, {coloredBossKeysDesc},  OptionCategory::Cosmetic, 1);
  Option ShowPostmanItem = Option::U8("Show Postman Item", {"Off", "On"}, {showPostmanItemDesc},     OptionCategory::Cosmetic, 1);
  Option CustomMusic     = Option::Bool("Custom Music",        {"Off", "On"}, {customMusicDesc},     OptionCategory::Cosmetic);
  Option CustomMusicOnly = Option::Bool("  Custom Music Only", {"Off", "On"}, {customMusicOnlyDesc}, OptionCategory::Cosmetic, 0, true);

  static std::vector<std::string> fanfareOptions = {"Off", "Only Fanfares", "Fanfares +\n                         Ocarina Music"};
  static std::vector<std::string_view> fanfareDescriptions = {fanfaresOffDesc, onlyFanfaresDesc, fanfaresOcarinaDesc};
  //TO-DO MUSIC RANDO
  
  //  Option ShuffleBGM =      Option::Bool("  Shuffle BGM",           {"Off", "On"},    {shuffleBGMDesc},                                                                                                                                                          OptionCategory::Cosmetic,               1); // On
  //  Option ShuffleFanfares = Option::U8  ("  Shuffle Fanfares",      {fanfareOptions}, {fanfareDescriptions},                                                                                                                                                     OptionCategory::Cosmetic,               1); // Fanfares only
  //  Option ShuffleOcaMusic = Option::Bool("  Shuffle Ocarina Music", {"Off", "On"},    {shuffleOcaMusicDesc},                                                                                                                                                     OptionCategory::Cosmetic,               1); // On

  // TO-DO Heart Color, Magic Color, Tatl Color
  std::vector<Option *> cosmeticOptions = {
    &CustomTunicColors,
    &HumanTunicColor,
    &DekuTunicColor,
    &GoronTunicColor,
    &ZoraTunicColor,
    &ColoredKeys,
    //&ColoredBossKeys,
    &ShowPostmanItem,
    &CustomMusic,
    &CustomMusicOnly,
    //&ShuffleBGM,
    //&ShuffleFanfares,
    //&ShuffleOcaMusic,
  };

 
  Menu loadSettingsPreset       = Menu::Action("Load Settings Preset",       LOAD_PRESET);
  Menu saveSettingsPreset       = Menu::Action("Save Settings Preset",       SAVE_PRESET);
  Menu deleteSettingsPreset     = Menu::Action("Delete Settings Preset",     DELETE_PRESET);
  Menu resetToDefaultSettings   = Menu::Action("Reset to Default Settings",  RESET_TO_DEFAULTS);

  std::vector<Menu *> settingsPresetItems = {
    &loadSettingsPreset,
    &saveSettingsPreset,
    &deleteSettingsPreset,
    &resetToDefaultSettings,
  };

  //Main Settings Options Submenu
  Menu logicSettings      = Menu::SubMenu("Logic Options",     &logicOptions);
  Menu tricks             = Menu::SubMenu("Logical Tricks", &trickMenus, false);
  Menu startingInventory  = Menu::SubMenu("Starting Inventory", &startingInventoryMenu, false);
  Menu excludeLocations   = Menu::SubMenu("Exclude Locations", &excludeLocationsMenu, false);
  Menu glitchSettings     = Menu::SubMenu("Glitch Options",    &GlitchMenu, false);
  Menu entranceSettings   = Menu::SubMenu("Entrance Settings", &entranceSettingsOptions);
  Menu otherSettings      = Menu::SubMenu("Other Settings", &otherSettingsOptions, false);
  Menu gameSettings       = Menu::SubMenu("Game Settings", &gameOptions);
  
  std::vector<Menu *> detailLogicSettings = {
      //&logicSettings,
      &excludeLocations,
      &tricks,
      // &glitchSettings,
  };
  Menu startingInventoryOptionals = Menu::SubMenu("Inventory Options", &startingInventoryOptions, false);
  Menu startingInventoryInventoryMenu = Menu::SubMenu("Main Inventory", &startingInventoryInventory, false);
  Menu startingInventoryMasksMenu = Menu::SubMenu("Masks", &startingInventoryMasks, false);
  Menu startingInventorySongsMenu = Menu::SubMenu("Songs", &startingInventorySongs, false);
  Menu startingInventoryUpgradesMenu = Menu::SubMenu("Upgrades", &startingInventoryUpgrades, false);
  Menu startingInventoryRemainsMenu = Menu::SubMenu("Boss Remains", &startingInventoryRemains, false);
  Menu startingInventoryTokensMenu = Menu::SubMenu("Tokens and Fairies", &startingInventoryTokensFairys, false);
  
  std::vector<Menu*> startingInventoryMenu = {
    &startingInventoryOptionals,
    &startingInventoryInventoryMenu,
    &startingInventoryMasksMenu,
    &startingInventorySongsMenu,
    &startingInventoryUpgradesMenu,
    &startingInventoryRemainsMenu,
    &startingInventoryTokensMenu,
  };
  Menu shuffleMajorItemsMenu = Menu::SubMenu("Major Items", &shuffleMajorItems);
  Menu shuffleSideQuestMenu = Menu::SubMenu("Side Quest Items", &shuffleSideQuestItems);
  std::vector<Menu*> shuffleItemsMenu = {
    &shuffleMajorItemsMenu,
    &shuffleSideQuestMenu,
    &shuffleDungeon,
    &itemPool,
    &startingInventory,

  };

  //Menu mainSettings = Menu::SubMenu("Main Settings", &mainSettingsOptions);
  Menu comfort = Menu::SubMenu("Comfort Settings", &comfortOptions);
  Menu ingameOptionsMenu = Menu::SubMenu("In-Game Options", &ingameOptions);
  Menu restorationSettings = Menu::SubMenu("Restoration Settings", &restorationOptions);
  Menu cutsceneSettings = Menu::SubMenu("Cutscene Settings", &cutsceneOptions);
  Menu settingsPresets          = Menu::SubMenu("Settings Presets",           &settingsPresetItems);
  Menu cosmetics                = Menu::SubMenu("Cosmetic Settings",          &cosmeticOptions);
  Menu generateRandomizer       = Menu::Action ("Generate Randomizer",        GENERATE_MODE);
  Menu shuffleItems             = Menu::SubMenu("Item Shuffle Settings",      &shuffleItemsMenu, false);
  Menu shuffleDungeon           = Menu::SubMenu("Dungeon Settings",           &dungeonSettingsOptions);
  Menu itemPool                 = Menu::SubMenu("Item Pool Settings",         &itemPoolSettingsOptions);
  Menu detailLogic              = Menu::SubMenu("Detailed Logic Settings",    &detailLogicSettings);
  Menu customInputs             = Menu::SubMenu("Custom Button Mapping",      &customButtons);


  //adding a menu with no options crashes, might fix later
  std::vector<Menu *> mainMenu = {
    &logicSettings,
    &gameSettings,
    &shuffleItems,
    //&shuffleDungeon,
    //&itemPool,
    //&startingInventory,
    &detailLogic,
    &comfort,
    &restorationSettings,
    &cutsceneSettings,
    &otherSettings,
    &customInputs,
    &ingameOptionsMenu,
    &cosmetics,
    &settingsPresets,
    &generateRandomizer,
  };

  //declared here, set in fill.cpp
  u32 LinksPocketRewardBitMask = 0;
  std::array<u32, 9> rDungeonRewardOverrides{};

  //Fills and returns a SettingsContext struct.
  //This struct is written to the code.ips patch and allows the game
  //to read what settings the player selected to make in game decisions.
    rnd::SettingsContext FillContext() {
    rnd::SettingsContext ctx = {};
    ctx.hashIndexes[0] = hashIconIndexes[0];
    ctx.hashIndexes[1] = hashIconIndexes[1];
    ctx.hashIndexes[2] = hashIconIndexes[2];
    ctx.hashIndexes[3] = hashIconIndexes[3];
    ctx.hashIndexes[4] = hashIconIndexes[4];

    // CustomButtons
    // CitraPrint("Adding Custom Inputs to SettingsContext");
    ctx.customMapButton = CustomButtonConvert(CustomMapButton.Value<u8>());
    ctx.customItemButton = CustomButtonConvert(CustomItemsButton.Value<u8>());
    ctx.customMaskButton = CustomButtonConvert(CustomMasksButton.Value<u8>());
  
    // If CustomNotebookButton is Default set it to Start
    if (CustomNotebookButton.Value<u8>() == u8(0)) {
      ctx.customNotebookButton = u32(Button::Start);
    }
    else {// otherwise run normal conversion
      ctx.customNotebookButton = CustomButtonConvert(CustomNotebookButton.Value<u8>());
    }
    
    // If IngameSpoilersButton is Default set it to Select
    if (IngameSpoilersButton.Value<u8>() == u8(0)) {
      ctx.customIngameSpoilerButton = u32(Button::Select);
    }
    else {// otherwise run normal conversion
      ctx.customIngameSpoilerButton = CustomButtonConvert(IngameSpoilersButton.Value<u8>()); 
    }

    // Mode/Logic Settings
    ctx.logic                = Logic.Value<u8>();
    ctx.locationsReachable = (LocationsReachable) ? 1 : 0;

    // Game Settings
    ctx.playOption = PlayOption.Value<u8>();
    ctx.generateSpoilerLog = GenerateSpoilerLogFile() ? 1 : 0;
    ctx.ingameSpoilers = ShowIngameSpoilers() ? 1 : 0;

    
    // Starting Inventory
    ctx.startingConsumables = (StartingConsumables) ? 1 : 0;
    ctx.startingMaxRupees = (StartingMaxRupees) ? 1 : 0;
    ctx.startingNutCapacity = StartingNutCapacity.Value<u8>();
    ctx.startingStickCapacity = StartingStickCapacity.Value<u8>();
    ctx.startingOcarina = (StartingOcarina) ? 1 : 0;
    ctx.startingNotebook = StartingNotebook.Value<u8>();
    ctx.startingBombBag = StartingBombBag.Value<u8>();
    ctx.startingBombchus = StartingBombchus.Value<u8>();
    ctx.startingHookshot = StartingHookshot.Value<u8>();
    ctx.startingHerosBow = StartingBow.Value<u8>();
    ctx.startingFireArrows = StartingFireArrows.Value<u8>();
    ctx.startingIceArrows = StartingIceArrows.Value<u8>();
    ctx.startingLightArrows = StartingLightArrows.Value<u8>();
    ctx.startingLensOfTruth = StartingLensOfTruth.Value<u8>();
    ctx.startingMagicBean = StartingMagicBean.Value<u8>();
    ctx.startingPowderKeg = StartingPowderKeg.Value<u8>();
    ctx.startingPictographBox = StartingPictographBox.Value<u8>();
    ctx.startingGreatFairySword = StartingGreatFairySword.Value<u8>();
    // parse starting bottles from index > itemID
    ctx.startingBottle1 = StartingBottleConvert(StartingBottle1.Value<u8>());
    ctx.startingBottle2 = StartingBottleConvert(StartingBottle2.Value<u8>());
    ctx.startingBottle3 = StartingBottleConvert(StartingBottle3.Value<u8>());
    ctx.startingBottle4 = StartingBottleConvert(StartingBottle4.Value<u8>());
    ctx.startingBottle5 = StartingBottleConvert(StartingBottle5.Value<u8>());
    ctx.startingBottle6 = StartingBottleConvert(StartingBottle6.Value<u8>());
    ctx.startingBottle7 = StartingBottleConvert(StartingBottle7.Value<u8>());
    // Songs
    ctx.startingOathToOrder = StartingOathToOrder.Value<u8>();
    ctx.startingEponasSong = StartingEponasSong.Value<u8>();
    ctx.startingSongOfStorms = StartingSongOfStorms.Value<u8>();
    ctx.startingSonataOfAwakening = StartingSonataOfAwakening.Value<u8>();
    ctx.startingGoronsLullaby = StartingGoronsLullaby.Value<u8>();
    ctx.startingNewWaveBossaNova = StartingNewWaveBossaNova.Value<u8>();
    ctx.startingElegyOfEmptiness = StartingElegyOfEmptiness.Value<u8>();
    ctx.startingSongOfSoaring = StartingSongOfSoaring.Value<u8>();
    ctx.startingSongOfHealing = StartingSongOfHealing.Value<u8>();
    ctx.startingSongOfTime = StartingSongOfTime.Value<u8>();
    // Upgrades
    ctx.startingKokiriSword = StartingKokiriSword.Value<u8>();
    ctx.startingShield = StartingShield.Value<u8>();
    ctx.startingMagicMeter = StartingMagicMeter.Value<u8>();
    ctx.startingDoubleDefense = StartingDoubleDefense.Value<u8>();
    ctx.startingHealth        = (StartingHealth.Value<u8>() + 2) % 20 + 1;
    ctx.startingWallet       = StartingWallet.Value<u8>();
    // Boss Remains
    ctx.startingOdolwaRemains = StartingOdolwaRemains.Value<u8>();
    ctx.startingGohtRemains = StartingGohtRemains.Value<u8>();
    ctx.startingGyorgRemains = StartingGyorgRemains.Value<u8>();
    ctx.startingTwinmoldRemains = StartingTwinmoldRemains.Value<u8>();
    // Tokens
    ctx.startingSwampTokens = StartingSwampToken.Value<u8>();
    ctx.startingOceanTokens = StartingOceanToken.Value<u8>();
    // Stray Fairies
    if (StrayFairysanity.Value<u8>() == 1/*Start With*/) {
      ctx.startingWoodfallStrays = 15;
      ctx.startingSnowheadStrays = 15;
      ctx.startingGreatBayStrays = 15;
      ctx.startingStoneTowerStrays = 15;
    }
    else { /*Do whatever the starting values are*/
      ctx.startingWoodfallStrays = StartingWoodfallStrays.Value<u8>();
      ctx.startingSnowheadStrays = StartingSnowheadStrays.Value<u8>();
      ctx.startingGreatBayStrays = StartingGreatBayStrays.Value<u8>();
      ctx.startingStoneTowerStrays = StartingStoneTowerStrays.Value<u8>();
    }
    // Masks
    ctx.startingDekuMask = StartingDekuMask.Value<u8>();
    ctx.startingGoronMask = StartingGoronMask.Value<u8>();
    ctx.startingZoraMask = StartingZoraMask.Value<u8>();
    ctx.startingBunnyHood = StartingBunnyHood.Value<u8>();
    ctx.startingKeatonMask = StartingKeatonMask.Value<u8>();
    ctx.startingPostmanHat = StartingPostmanHat.Value<u8>();
    ctx.startingAllNightMask = StartingAllNightMask.Value<u8>();
    ctx.startingBlastMask = StartingBlastMask.Value<u8>();
    ctx.startingStoneMask = StartingStoneMask.Value<u8>();
    ctx.startingGreatFairyMask = StartingGreatFairyMask.Value<u8>();
    ctx.startingBremenMask = StartingBremenMask.Value<u8>();
    ctx.startingDonGerosMask = StartingDonGeroMask.Value<u8>();
    ctx.startingMaskOfScents = StartingMaskOfScents.Value<u8>();
    ctx.startingRomanisMask = StartingRomanisMask.Value<u8>();
    ctx.startingCircusLeadersMask = StartingCircusLeaderMask.Value<u8>();
    ctx.startingKafeiMask = StartingKafeiMask.Value<u8>();
    ctx.startingCouplesMask = StartingCouplesMask.Value<u8>();
    ctx.startingKamarosMask = StartingKamarosMask.Value<u8>();
    ctx.startingGibdosMask = StartingGibdosMask.Value<u8>();
    ctx.startingGaroMask = StartingGaroMask.Value<u8>();
    ctx.startingCaptainsHat = StartingCaptainsHat.Value<u8>();
    ctx.startingGiantsMask = StartingGiantsMask.Value<u8>();
    ctx.startingFierceDeityMask = StartingFierceDeityMask.Value<u8>();
    ctx.startingMaskOfTruth = StartingMaskOfTruth.Value<u8>();

    // Item Shuffle Menus
    ctx.shuffleSongs = ShuffleSongs.Value<u8>();
    ctx.tokensanity          = (Tokensanity) ? 1:0;
    ctx.shuffleKokiriSword = (ShuffleKokiriSword) ? 1 : 0;
    ctx.shuffleStartingShield = (ShuffleStartingShield) ? 1 : 0;
    ctx.shuffleMerchants = (ShuffleMerchants) ? 1 : 0;
    ctx.mapsAndCompasses = MapsAndCompasses.Value<u8>();
    ctx.keysanity = Keysanity.Value<u8>();
    ctx.bossKeysanity = BossKeysanity.Value<u8>();
    ctx.strayFairysanity = StrayFairysanity.Value<u8>();
    ctx.shuffleRewards = ShuffleRewards.Value<u8>();
    ctx.shuffleGreatFairyRewards = ShuffleGFRewards.Value<u8>();

    ctx.masksNeededToEnterMoon = 4 - MoonRemainsRequired.Value<u8>();
    ctx.masksNeededForVictory = 4 - MajoraRemainsRequired.Value<u8>();

    // Item Pool Settings Menu
    ctx.itemPoolValue = ItemPoolValue.Value<u8>();
    ctx.skipBombersMinigame = (SkipBombersMinigame) ? 1 : 0;
    ctx.maskOfTruthRequiredForGossip = GossipStoneHints.Value<u8>() == 1 ? 0 : 1;

    // Other Settings Menu
    ctx.iceTrapValue = IceTrapValue.Value<u8>();
    ctx.compassesShowWotH = (CompassShowWoTH) ? 1 : 0;
    ctx.damageMultiplier     = DamageMultiplier.Value<u8>();
    ctx.chestAnimations      = (ChestAnimations) ? 1 : 0;
    ctx.chestSize            = (ChestSize) ? 1 : 0;
    ctx.enableMoreIceTraps = (IceTrapTypes) ? 1 : 0;

    // Ingame Options Menu
    ctx.ingameLTargeting = IngameLTargeting.Value<u8>();
    ctx.ingameFirstPersonCamera = IngameFirstPersonCamera.Value<u8>();
    ctx.ingameFreeCamera = IngameFreeCamera.Value<u8>();
    ctx.ingameMotionControls = IngameMotionControls.Value<u8>();
    ctx.ingameSwimmingControls = IngameSwimmingControls.Value<u8>();
    ctx.ingameAdjustVolume = IngameAdjustVolume.Value<u8>();
    ctx.skipSongReplays = IngameFastSongs.Value<u8>();
    ctx.muteSoundEffects = (IngameMuteSound) ? 1 : 0;
    ctx.muteBackgroundMusic = (IngameMuteBGM) ? 1 : 0;
    ctx.shuffleMusic = ShuffleMusic.Value<u8>();
    ctx.shuffleSFX = IngameShuffleSFX.Value<u8>();
    ctx.shuffleSFXFootsteps = (IngameShuffleFootsteps) ? 1 : 0;
    ctx.shuffleSFXLinkVoice = (IngameShuffleLinkVoice) ? 1 : 0;
    ctx.ingameCameraSpeedMult = ParseCameraSpeed();

    // Comfort Settings Menu    
    ctx.blastMaskCooldown = BlastMaskCooldown.Value<u8>();
    ctx.enableNoAnimationTransform = (FastMasks) ? 1 : 0;
    ctx.enableBomberAnimationSkipping = (NotebookAnimations) ? 1 : 0;
    ctx.useFierceDeityAnywhere = (FierceDeityAnywhere) ? 1 : 0;
    
    // Restoration Features
    ctx.enableFastZoraSwim = (FastZoraSwim) ? 1 : 0;
    ctx.enableOcarinaDiving = (OcarinaDive) ? 1 : 0;
    ctx.enableFastMaskTransform = (DpadTransform) ? 1 : 0;
    ctx.enableFastOcarina = (DpadOcarina) ? 1 : 0;
    ctx.enableFastArrowSwap = (DpadArrows) ? 1 : 0;
    ctx.twinmoldRestoration = (TwinmoldRestoration) ? 1 : 0;
    
    // Cutscene Skips
    ctx.skipHMSCutscenes = (SkipHMSCutscenes) ? 1 : 0;
    ctx.skipDarmaniCutscene = (SkipDarmaniCutscenes) ? 1 : 0;
    ctx.skipMikauCutscene = (SkipMikauCutscenes) ? 1 : 0;
    ctx.skipGiantsCutscene = (SkipGiantCutscenes) ? 1 : 0;
    ctx.skipPiratesCs = (SkipPirateCutscenes) ? 1 : 0;
    
    // Trial Skips
    ctx.odolwaTrialSkip = (OdolwaTrialSkip) ? 1 : 0;
    ctx.gohtTrialSkip = (GohtTrialSkip) ? 1 : 0;
    ctx.gyorgTrialSkip = (GyorgTrialSkip) ? 1 : 0;
    ctx.twinmoldTrialSkip = (TwinmoldTrialSkip) ? 1 : 0;

    // Cosmetics
    ctx.customTunicColors = (CustomTunicColors) ? 1 : 0;
    for (size_t i = 0; i < finalTunicColors.size(); i++) {
      ctx.seedTunicColors[i] = (CustomTunicColors) ? std::strtoul(finalTunicColors[i].c_str(), nullptr, 16) : 0;
    }
    ctx.coloredKeys = (ColoredKeys) ? 1 : 0;
    ctx.coloredBossKeys = (ColoredBossKeys) ? 1 : 0;
    ctx.showPostmanItem = (ShowPostmanItem) ? 1 : 0;

    // Unused?
    ctx.skipMinigamePhases = (SkipMinigamePhases) ? 1 : 0;
    ctx.skipEponaRace = (SkipEponaRace) ? 1 : 0;
    ctx.startingSpinSettting = (StartingSpin) ? 1 : 0;
    ctx.ammoDrops = (AmmoDrops) ? 1 : 0;
    ctx.heartDropRefill = (HeartDropRefills) ? 1 : 0;

    // Entrance Shuffle (eventually)
    ctx.shuffleDungeonEntrances = (ShuffleDungeonEntrances) ? 1 : 0;
    
    //TODO: 
    //ctx.toggleAllTricks = ToggleAllTricks.Value<u8>();
    //ctx.logicGrottosWithoutAgony = LogicGrottosWithoutAgony.Value<u8>();

    return ctx;
  }
  
  u8 StartingBottleConvert(u8 startingBottle) {
      u8 startingBottleValue = 0;

      if (startingBottle == u8(1)) {
        startingBottleValue = 0x12;//Empty Bottle
      }
      else if (startingBottle == u8(2)) {
        startingBottleValue = 0x13;//Red Potion
      }
      else if (startingBottle == u8(3)) {
        startingBottleValue = 0x14;//Green Potion
      }
      else if (startingBottle == u8(4)) {
        startingBottleValue = 0x15;//Blue Potion
      }
      else if (startingBottle == u8(5)) {
        startingBottleValue = 0x16;//Fairy
      }
      else if (startingBottle == u8(6)) {
        startingBottleValue = 0x17;//Deku Princess
      }
      else if (startingBottle == u8(7)) {
        startingBottleValue = 0x18;//Milk
      }
      else if (startingBottle == u8(8)) {
        startingBottleValue = 0x19;//Half Milk
      }
      else if (startingBottle == u8(9)) {
        startingBottleValue = 0x1a;//Fish
      }
      else if (startingBottle == u8(10)) {
        startingBottleValue = 0x1b;//Bugs
      }
      else if (startingBottle == u8(11)) {
        startingBottleValue = 0x1e;//Big Poe
      }
      else if (startingBottle == u8(12)) {
        startingBottleValue = 0x1f;//Spring Water
      }
      else if (startingBottle == u8(13)) {
        startingBottleValue = 0x20;//Hot Spring Water
      }
      else if (startingBottle == u8(14)) {
        startingBottleValue = 0x21;//Zora Egg
      }
      else if (startingBottle == u8(15)) {
        startingBottleValue = 0x22;//Gold Dust
      }
      else if (startingBottle == u8(16)) {
        startingBottleValue = 0x23;//Mushroom
      }
      else if (startingBottle == u8(17)) {
        startingBottleValue = 0x24;//Seahorse
      }
      else if (startingBottle == u8(18)) {
        startingBottleValue = 0x25;//Chateau Romani
      }
      else if (startingBottle == u8(19)) {
        startingBottleValue = 0x26;//Mystery Milk
      }
      else if (startingBottle == u8(20)) {
        startingBottleValue = 0x27;//Spoiled Mystery Milk
      }

      return startingBottleValue;
  }
  
  u32 customButtonValue;
  u32 CustomButtonConvert(u8 customButton)
  {
    // CitraPrint("Converting Custom Inputs");
    
    if (customButton == u8(0)) {//Default
      customButtonValue = 0;
    } 
    else if (customButton == u8(1)) {//Start
      customButtonValue = u32(Button::Start);
    } 
    else if (customButton == u8(2)) {//Select
      customButtonValue = u32(Button::Select);
    } 
    else if (customButton == u8(3)) {//Start + Select
      customButtonValue = u32(Button::Start) + u32(Button::Select);
    } 
    else if (customButton == u8(4)) {//L + Start 
      customButtonValue = u32(Button::L) + u32(Button::Start);
    } 
    else if (customButton == u8(5)) {//L + Select
      customButtonValue = u32(Button::L) + u32(Button::Select);
    } 
    else if (customButton == u8(6)) {//R + Start
      customButtonValue = u32(Button::R) + u32(Button::Start);
    } 
    else if (customButton == u8(7)) {//R + Select
      customButtonValue = u32(Button::R) + u32(Button::Select);
    } 
    else if (customButton == u8(8)) {//L + ZL
      customButtonValue = u32(Button::L) + u32(Button::ZL);
    } 
    else if (customButton == u8(9)) {//L + ZR
      customButtonValue = u32(Button::L) + u32(Button::ZR);
    } 
    else if (customButton == u8(10)) {//R + ZL
      customButtonValue = u32(Button::R) + u32(Button::ZL);
    } 
    else if (customButton == u8(11)) {//R + ZR
      customButtonValue = u32(Button::R) + u32(Button::ZR);
    } 
    else if (customButton == u8(12)) {//ZL + ZR
      customButtonValue = u32(Button::ZL) + u32(Button::ZR);
    } 
    else if (customButton == u8(13)) {//ZL + Start
      customButtonValue = u32(Button::ZL) + u32(Button::Start);
    } 
    else if (customButton == u8(14)) {//ZL + Select
      customButtonValue = u32(Button::ZL) + u32(Button::Select);
    } 
    else if (customButton == u8(15)) {//ZR + Start
      customButtonValue = u32(Button::ZR) + u32(Button::Start);
    } 
    else if (customButton == u8(16)) {//ZR + Select
      customButtonValue = u32(Button::ZR) + u32(Button::Select);
    }     

    return customButtonValue;
  }

  float ParseCameraSpeed() {
    return std::stof(cameraSpeedOptions[IngameCameraSpeed.Value<u8>()]);
  }

  //Set default cosmetics where the default is not the first option
  static void SetDefaultCosmetics() {
    for (auto op : cosmeticOptions) {
      op->SetToDefault();
    }
  }

  //One-time initialization
  void InitSettings() {
    //Set up token options
    //TODO: Create new 'number range' option type so this isn't necessary
    std::vector<std::string> StokenOptions;
    StokenOptions.reserve(31);
    for (int i = 0; i <= 30; i++) {
      StokenOptions.push_back(std::to_string(i));
    }
    std::vector<std::string> OtokenOptions;
    OtokenOptions.reserve(31);
    for (int i = 0; i <= 30; i++) {
      OtokenOptions.push_back(std::to_string(i));
    }
    std::vector<std::string> StrayOptions;
    StrayOptions.reserve(16);
    for (int i = 0; i <= 15; i++) {
      StrayOptions.push_back(std::to_string(i));
    }
	  StartingSwampToken.SetOptions(StokenOptions);
    StartingOceanToken.SetOptions(OtokenOptions);
    StartingWoodfallStrays.SetOptions(StrayOptions);
    StartingSnowheadStrays.SetOptions(StrayOptions);
    StartingGreatBayStrays.SetOptions(StrayOptions);
    StartingStoneTowerStrays.SetOptions(StrayOptions);

    //Create Location Exclude settings
    AddExcludedOptions();

    SetDefaultSettings();
  }

  //Set default settings for all settings
  void SetDefaultSettings() {
      
      for (auto op : comfortOptions) {
          op->SetToDefault();
      }
      for (auto op : restorationOptions) {
          op->SetToDefault();
      }
    for (auto op : cutsceneOptions) {
        op->SetToDefault();
    }
      for (auto op : cosmeticOptions) {
          op->SetToDefault();
      }
    for (auto menu : excludeLocationsMenu) {
      for (auto op : *menu->settingsList) {
        op->SetToDefault();
      }
    }
    for (auto op : startingInventoryOptions) {
      op->SetToDefault();
    }
    for (auto op : startingInventoryInventory) {
      op->SetToDefault();
    }
    for (auto op : startingInventoryMasks) {
      op->SetToDefault();
    }
    for (auto op : startingInventorySongs) {
      op->SetToDefault();
    }
    for (auto op : startingInventoryUpgrades) {
      op->SetToDefault();
    }
    for (auto op : startingInventoryRemains) {
      op->SetToDefault();
    }
    for (auto op : startingInventoryTokensFairys) {
      op->SetToDefault();
    }
    for (auto op : logicOptions) {
      op->SetToDefault();
    }
    for (auto op : shuffleMajorItems) {
        op->SetToDefault();
    }
    for (auto op : shuffleSideQuestItems) {
        op->SetToDefault();
    }
    for (auto op : otherSettingsOptions) {
        op->SetToDefault();
    }
    for (auto op : dungeonSettingsOptions) {
      op->SetToDefault();
    }
    for (auto op : entranceSettingsOptions) {
      op->SetToDefault();
    }

    for (auto op : itemPoolSettingsOptions) {
      op->SetToDefault();
    }
    
    for (auto op : ingameOptions) {
      op->SetToDefault();
    }

      for (auto loc : allLocations) {
      Location(loc)->GetExcludedOption()->SetToDefault();
    }

    for (auto op : customButtons) {
      op->SetToDefault();
    }

    for (auto op : NoviceTrickOptions) {
      op->SetToDefault();
    }
    for (auto op : IntermediateTrickOptions) {
      op->SetToDefault();
    }
    for (auto op : ExpertTrickOptions) {
      op->SetToDefault();
    }

    for (auto op : NoviceGlitchOptions) {
      op->SetToDefault();
    }
    for (auto op : IntermediateGlitchOptions) {
      op->SetToDefault();
    }
    for (auto op : ExpertGlitchOptions) {
      op->SetToDefault();
    }


    SetDefaultCosmetics();

    ResolveExcludedLocationConflicts();
    for (Menu* menu : Settings::GetAllOptionMenus()) { 
      menu->ResetMenuIndex();
    }
  }
  
  //Include and Lock the desired locations
  static void IncludeAndHide(std::vector<LocationKey> locations) {
    for (LocationKey loc : locations) {
      Location(loc)->GetExcludedOption()->SetSelectedIndex((u8)ExcludeLocationSetting::INCLUDE);
      Location(loc)->GetExcludedOption()->Hide();
   }
  }

  //Unlock the desired locations
  static void Unhide(std::vector<LocationKey> locations) {
    for (LocationKey loc : locations) {
      Location(loc)->GetExcludedOption()->Unhide();
    }
  }
  

  //Used for Starting Inventory options, enables/disables the options or expands/collapses each category based on their index number
  /*void CollapseCategory(Option startingInventorySections, int startNum, int endNum) {
    for(int i = startNum; i < endNum ;++i){
      switch(startingInventorySections.Value<u8>()) {
        case 0:
          startingInventoryOptions[i]->Hide();
          startingInventoryOptions[i]->SetSelectedIndex(0);
          break;
        case 1:
          startingInventoryOptions[i]->Hide();
          if (startingInventorySections.GetName() == "Equipment & Upgrades") {
            startingInventoryOptions[i]->SetSelectedIndex((startingInventoryOptions[i]->GetOptionCount())-2);
          } else {
            startingInventoryOptions[i]->SetSelectedIndex((startingInventoryOptions[i]->GetOptionCount())-1);
          }
          break;
        case 2:
          startingInventoryOptions[i]->Unhide();
          break;
      }
    }
  }*/

  //This function will hide certain locations from the Excluded Locations
  //menu if the player's current settings would require non-junk to be placed
  //at those locations. Excluded locations will have junk placed at them.
  
  void ResolveExcludedLocationConflicts() {

      //For now, just always hide shop locations, as not sure how to handle hiding them-
      //1-4 should always be hidden, while the others should be settings dependent, but random shopsanity makes that more complicated...
      //Excluded shop locations are also wonky
      std::vector<LocationKey> shopLocations = GetLocations(everyPossibleLocation, Category::cShop);
      if (!Shopsanity) {
        IncludeAndHide(shopLocations);
      }
      else {
        Unhide(shopLocations);
      }

      //Force include song locations
     std::vector<LocationKey> songLocations = GetLocations(everyPossibleLocation, Category::cSong);
      //Unhide all song locations, then lock necessary ones
      if (ShuffleSongs.Value<u8>() == 0) {
          IncludeAndHide(songLocations);
      }
      else {
        Unhide(songLocations);
      }
      if (!ShuffleSoaring) {
        IncludeAndHide({SOUTHERN_SWAMP_MUSIC_STATUE});
      }
      if (StartingSongOfTime.Value<u8>() == 0) {
        IncludeAndHide({CLOCK_TOWER_SONG_OF_TIME});
      }
     //Force Include Dungeon Rewards
     std::vector<LocationKey> DungeonRewards = GetLocations(everyPossibleLocation, Category::cDungeonReward);
     if (ShuffleRewards.Is((u8)RewardShuffleSetting::REWARDSHUFFLE_END_OF_DUNGEON)) {
         IncludeAndHide(DungeonRewards);
     }
     else {
         Unhide(DungeonRewards);
     }

     //Heart Containers
     std::vector<LocationKey> HeartContainers = GetLocations(everyPossibleLocation,Category::cBossHeart);
     if (!ShuffleHeartContainers){
      IncludeAndHide(HeartContainers);
     }
     else {
      Unhide(HeartContainers);
     }
     //Ocarina
     if (StartingOcarina.Value<u8>() == 0) {
      Unhide({CLOCK_TOWER_OCARINA_OF_TIME});
      }
     else{
      IncludeAndHide({CLOCK_TOWER_OCARINA_OF_TIME});
     }
     

     //Force hide Deku Princess
     IncludeAndHide({WOODFALL_TEMPLE_DEKU_PRINCESS});
     
      //Force Include Vanilla Skulltula locations
      std::vector<LocationKey> SwampSkulltulaLocations = GetLocations(everyPossibleLocation, Category::cSwampSkulltula);
      std::vector<LocationKey> OceanSkulltulaLocations = GetLocations(everyPossibleLocation, Category::cOceanSkulltula);
      if(!Tokensanity) {
        IncludeAndHide(SwampSkulltulaLocations);
        IncludeAndHide(OceanSkulltulaLocations);
      }
      else {
        Unhide(SwampSkulltulaLocations);
        Unhide(OceanSkulltulaLocations);
      }
      
      //Force Include scrubs if Scrubsanity is Off
      std::vector<LocationKey> scrubLocations = GetLocations(everyPossibleLocation, Category::cDekuScrub);
      if (!Scrubsanity) { //.Is(OFF)
          IncludeAndHide(scrubLocations);
      }
      else {
          Unhide(scrubLocations);
      }

      //Force include Cows if Shuffle Cows is Off
      std::vector<LocationKey> cowLocations = GetLocations(everyPossibleLocation, Category::cCow);
      if (ShuffleCows) {
          Unhide(cowLocations);
      }
      else {
          IncludeAndHide(cowLocations);
      }

      //Force Include Anju & Kafei Items
      std::vector<LocationKey> kafeiLocations = GetLocations(everyPossibleLocation, Category::cAnjuAndKafei);
      if (ShuffleTradeItems) {
        Unhide(kafeiLocations);
      }
      else {
        IncludeAndHide(kafeiLocations);
      }

      //Force include Deku Trade Items
      std::vector<LocationKey> dekuLocations = GetLocations(everyPossibleLocation, Category::cTradeItem);
      if (ShuffleMerchants) {
        Unhide(dekuLocations);
      }
      else {
        IncludeAndHide(dekuLocations);
      }

      //Force include Tingle Maps
      std::vector<LocationKey> tingleLocations = GetLocations(everyPossibleLocation, Category::cTingleMap);
      if (ShuffleTingleMaps) {
        Unhide(tingleLocations);
      }
      else {
        IncludeAndHide(tingleLocations);
      }

      //Force Include Bombers Notebook
      std::vector<LocationKey> notebookLocation = GetLocations(everyPossibleLocation, Category::cNotebook);
      if (!ShuffleBombersNotebook || (StartingSongOfHealing.Value<u8>()==1)) {
        IncludeAndHide(notebookLocation);
      }
      else {
        Unhide(notebookLocation);
      }

      //Force Include Zora Eggs
      std::vector<LocationKey> eggLocations = GetLocations(everyPossibleLocation, Category::cZoraEgg);
      IncludeAndHide(eggLocations);

      //Force Include Great Fairy
      std::vector<LocationKey> gfLocations = GetLocations(everyPossibleLocation, Category::cFairyFountain);
      if (ShuffleGFRewards.Is((u8)GreatFairyRewardShuffleSetting::GFREWARDSHUFFLE_ANYWHERE)){
        Unhide(gfLocations);
      }
      else {
        IncludeAndHide(gfLocations);
      }

      //Force Include Main Inventory
      std::vector<LocationKey> maininventoryLocations = GetLocations(everyPossibleLocation, Category::cMainInventory);
      if (ShuffleMainInventory) {
        Unhide(maininventoryLocations);
      }
      else {
        IncludeAndHide(maininventoryLocations);
      }

      //Force include Masks
      std::vector<LocationKey> maskLocations = GetLocations(everyPossibleLocation, Category::cVanillaMask);
      if (ShuffleMasks) {
        Unhide(maskLocations);
      }
      else {
        IncludeAndHide(maskLocations);
      }

      //Force include Transformation Masks
      std::vector<LocationKey> transformLocations = GetLocations(everyPossibleLocation, Category::cTransformMask);
      if (!ShuffleTransformation) {
        IncludeAndHide(transformLocations);
      }
      else {
        Unhide(transformLocations);
        if (StartingSongOfHealing.Value<u8>()==1) {
          IncludeAndHide({HMS_DEKU_MASK});
        }
      }

      //Force include Piece of Heart
      std::vector<LocationKey> heartPieceLocations = GetLocations(everyPossibleLocation, Category::cVanillaHeartPiece);
      if (ShufflePiecesOfHeart) {
        Unhide(heartPieceLocations);
      }
      else {
        IncludeAndHide(heartPieceLocations);
      }

      //Force include Fierce Deity
      std::vector<LocationKey> fdmLocation = GetLocations(everyPossibleLocation, Category::cFDM);
      if (ShuffleFierceDeity) {
        Unhide(fdmLocation);
      }
      else {
        IncludeAndHide(fdmLocation);
      }

      //Force include Moon Items
      std::vector<LocationKey> moonItemLocations = GetLocations(everyPossibleLocation, Category::cMoonItems);
      if (ShuffleMoonItems) {
        Unhide(moonItemLocations);
      }
      else {
        IncludeAndHide(moonItemLocations);
      }

      //Force include Magic Bean salesman if Shuffle Magic Beans is off
      if (ShuffleMagicBeans) {
          Unhide({ DEKU_PALACE_BEAN_SELLER });
      }
      else {
          IncludeAndHide({ DEKU_PALACE_BEAN_SELLER });
      }

      //Force include Map and Compass Chests when Vanilla
      std::vector<LocationKey> mapChests = GetLocations(everyPossibleLocation, Category::cVanillaMap);
      std::vector<LocationKey> compassChests = GetLocations(everyPossibleLocation, Category::cVanillaCompass);
      if (MapsAndCompasses.Is((u8)MapsAndCompassesSetting::MAPSANDCOMPASSES_VANILLA)) {
          IncludeAndHide(mapChests);
          IncludeAndHide(compassChests);
      }
      else {
          Unhide(mapChests);
          Unhide(compassChests);
      }
      
      //Force include Vanilla Small Key Locations (except gerudo Fortress) on Vanilla Keys
      std::vector<LocationKey> smallKeyChests = GetLocations(everyPossibleLocation, Category::cVanillaSmallKey);
      if (Keysanity.Is((u8)KeysanitySetting::KEYSANITY_VANILLA)) {
          IncludeAndHide(smallKeyChests);
      }
      else {
          Unhide(smallKeyChests);
      }

      //Force include Boss Key Chests if Boss Keys are Vanilla
      std::vector<LocationKey> bossKeyChests = GetLocations(everyPossibleLocation, Category::cVanillaBossKey);
      if (BossKeysanity.Is((u8)BossKeysanitySetting::BOSSKEYSANITY_VANILLA)) {
          IncludeAndHide(bossKeyChests);
      }
      else {
          Unhide(bossKeyChests);
      }

      //Forcce include Boss Heart Containers if Heart Containers are Vanilla
      std::vector<LocationKey> heartContainers = GetLocations(everyPossibleLocation, Category::cBossHeart);
      if (!ShuffleHeartContainers) {
        IncludeAndHide(heartContainers);
      }
      else {
        Unhide(heartContainers);
      }

      //Force include Stray Fairies if Stray Fairy Sanity is Vanilla
      std::vector<LocationKey> strayFairies = GetLocations(everyPossibleLocation, Category::cVanillaStrayFairy);
      if ((StrayFairysanity.Value<u8>() != (u8)4) || (StrayFairysanity.Value<u8>() != (u8)5)) {
        Unhide(strayFairies);
      }
      else {
        IncludeAndHide(strayFairies);
      }
    if (!ShuffleCTStray) {
      IncludeAndHide( {LAUNDRY_POOL_SF} );
    }
    else {
      Unhide( {LAUNDRY_POOL_SF} );
    }

    //Extra Checks
    std::vector<LocationKey> extraChecks = GetLocations(everyPossibleLocation, Category::cExtraChecks);
    if (!ExtraChecks) {
      IncludeAndHide(extraChecks);
    }
    else {
      Unhide(extraChecks);
    }

    //Extra Minigames
    std::vector<LocationKey> extraMinigames = GetLocations(everyPossibleLocation, Category::cExtraMinigames);
    if (!ExtraMinigames) {
      IncludeAndHide(extraMinigames);
    }
    else {
      Unhide(extraMinigames);
    }
    
    //Hide alternate check locations
    std::vector<LocationKey> altLocations = GetLocations(everyPossibleLocation, Category::cAlternateCheck);
    IncludeAndHide(altLocations);
      
  }

  //Hide certain settings if they aren't relevant or Lock settings if they
  //can't be changed due to another setting that was chosen. (i.e. Closed Forest
  //will force Starting Age to Child).
  void ForceChange(u32 kDown, Option* currentSetting) {

      //Lock Shuffle Heart Pieces if the item pool is set to Plentiful, since heart piece locations are used to extra items
      if (ItemPoolValue.Is(ItemPoolSetting::ITEMPOOL_PLENTIFUL)) {
        ShufflePiecesOfHeart.SetSelectedIndex(1);
        ShufflePiecesOfHeart.Lock();
      } else {
        ShufflePiecesOfHeart.Unlock();
      }

    //Groups the item categories; bottles are handled separately because the proper item is Empty Bottle (1)
    /*  CollapseCategory(StartingInventoryToggle, 3, 25);
      CollapseCategory(StartingMaskToggle, 26, 50);
      CollapseCategory(StartingSongsToggle, 51, 60);
      CollapseCategory(StartingUpgradesToggle, 61, 67);
      CollapseCategory(StartingQuestToggle, 68, 72);
    for(int i = 18; i < 25 ;++i) {
      switch(StartingInventoryToggle.Value<u8>()) {
        case 0:
          startingInventoryOptions[i]->Hide();
          startingInventoryOptions[i]->SetSelectedIndex(0);
          break;
        case 1:
          startingInventoryOptions[i]->Hide();
          startingInventoryOptions[i]->SetSelectedIndex(1);
          break;
        case 2:
          startingInventoryOptions[i]->Unhide();
          break;
      }
    }*/

   

    //Only hide the options for now, select them later in UpdateSettings()
    RandomizeAllSettings();
      

    //Only show hint options if hints are enabled
    /*if (GossipStoneHints.Is(HINTS_NO_HINTS)) {
      ClearerHints.Hide();
      HintDistribution.Hide();
    } else {
      ClearerHints.Unhide();
      HintDistribution.Unhide();
    }*/
    //If starting with Song of Healing and transformation masks / notebook are unshuffled then also start with those 
    if (StartingSongOfHealing.Value<u8>() == 1){
      //if starting with Song of Healing hide the exclude locations for Deku Mask and Notebook
      IncludeAndHide({HMS_DEKU_MASK});
      IncludeAndHide({HMS_BOMBERS_NOTEBOOK});
      if (!ShuffleTransformation) {
        StartingDekuMask.SetSelectedIndex(1);
        StartingDekuMask.Lock();
        StartingDekuMask.Hide();
      }
      else {
        StartingDekuMask.Unlock();
        StartingDekuMask.Unhide();
      }
      if (!ShuffleBombersNotebook) {
        StartingNotebook.SetSelectedIndex(1);
        StartingNotebook.Lock();
        StartingNotebook.Hide();
      }
      else {
        StartingNotebook.Unlock();
        StartingNotebook.Unhide();
      }
    }
    //if not starting with Song of Healing unhide the exclude locations for Deku Mask and Notebook
    else{
      Unhide({HMS_BOMBERS_NOTEBOOK});
      Unhide({HMS_DEKU_MASK});
    }

    if (RemoveDoubleDefense) {
      StartingDoubleDefense.SetSelectedIndex(0);
      StartingDoubleDefense.Lock();
    } else {
      StartingDoubleDefense.Unlock();
    }


    //Tunic Colors
    for (Option* tunicColor : tunicColorOptions) {
      if (CustomTunicColors) {
        tunicColor->Unhide();
      } else {
        tunicColor->Hide();
        tunicColor->SetSelectedIndex(tunicColor == &HumanTunicColor ? TUNIC_KOKIRI_GREEN : TUNIC_SAME_AS_HUMAN);
      }
    }

    // Music
    if (CustomMusic) {
      CustomMusicOnly.Unhide();
    } else {
      CustomMusicOnly.Hide();
      CustomMusicOnly.SetSelectedIndex(0);
    }
//    if (ShuffleMusic) {
//      ShuffleBGM.Unhide();
//      ShuffleFanfares.Unhide();
//      if(ShuffleFanfares.Is(2)) // Fanfares + ocarina
//        ShuffleOcaMusic.Hide();
//      else
//        ShuffleOcaMusic.Unhide();
//    } else {
//      ShuffleBGM.Hide();
//      ShuffleFanfares.Hide();
//      ShuffleOcaMusic.Hide();
//    }

    // Playing on console and selected game region does not match console region
    if (!PlayOption && ((!RegionSelect && SystemInfo_GetRegion() != CFG_REGION_USA) || (RegionSelect && SystemInfo_GetRegion() != CFG_REGION_EUR))) {
        LanguageSelect.Unhide();

        if (LanguageSelect.Is(LANGUAGE_NONE)) {
            switch(SystemInfo_GetLanguage()) {
                case CFG_LANGUAGE_FR:
                    LanguageSelect.SetSelectedIndex(LANGUAGE_FRENCH);
                    break;
                case CFG_LANGUAGE_ES:
                    LanguageSelect.SetSelectedIndex(LANGUAGE_SPANISH);
                    break;
                case CFG_LANGUAGE_DE:
                    LanguageSelect.SetSelectedIndex(LANGUAGE_GERMAN);
                    break;
                case CFG_LANGUAGE_IT:
                    LanguageSelect.SetSelectedIndex(LANGUAGE_ITALIAN);
                    break;
                default:
                    LanguageSelect.SetSelectedIndex(LANGUAGE_ENGLISH);
            }
        }

        if (LanguageSelect.Value<u8>() < LANGUAGE_ENGLISH) {
            LanguageSelect.SetSelectedIndex((RegionSelect) ? LANGUAGE_ITALIAN : LANGUAGE_SPANISH);
        }

        if (LanguageSelect.Value<u8>() > ((RegionSelect) ? LANGUAGE_ITALIAN : LANGUAGE_SPANISH)) {
            LanguageSelect.SetSelectedIndex(LANGUAGE_ENGLISH);
        }
    } else {
        LanguageSelect.Hide();
        LanguageSelect.SetSelectedIndex(LANGUAGE_NONE);
    }
    
    //There was code here to force set Song of Soaring and Song of Time to off if the overarching SongSanity setting was set to off.
    //I chose not to include it because it allows for the choice to randomize only those two songs outside of the other songs grouped
    //into Songsanity since they are already coded in item_pool.cpp to be added to the pool separately based on these settings anyways
    //so locking them out just removes that choice which is less fun than allowing it.

    ResolveExcludedLocationConflicts();
  }


  // Randomizes all settings in a category if chosen
  // Hides all relevant options
  void RandomizeAllSettings(const bool selectOptions /*= false*/) {
    // Entrance Settings
    for (Option* option : entranceSettingsOptions) {
      if (option == &RandomEntranceSettings) {
        continue;
      }
      if (!RandomEntranceSettings) {
        option->Unhide();
        continue;
      }
      option->Hide();
      if (selectOptions) {
        option->SetSelectedIndex(Random(0, option->GetOptionCount()));
      }
    }
  /*
    // Open Settings
    if (RandomizeOpen) {
      // Skip RandomizeOpen Option
      for (size_t i = 1; i < openOptions.size(); i++) {
        //hide options
        openOptions[i]->Hide();

        //randomize options
        if (selectOptions) {
          openOptions[i]->SetSelectedIndex(Random(0,openOptions[i]->GetOptionCount()));
        }
      }
      
    }
    else {
      for (size_t i = 1; i < openOptions.size(); i++) {
        openOptions[i]->Unhide();
      }
    }

   
    // Shuffle Settings
    if (RandomizeShuffle) {
      // Still displays if previously locked
      LinksPocketItem.Unlock();
      // Skip RandomizeShuffle Option
      for (size_t i=1; i < shuffleOptions.size(); i++) {
        shuffleOptions[i]->Hide();
        //randomize options
        if (selectOptions) {
          shuffleOptions[i]->SetSelectedIndex(Random(0,shuffleOptions[i]->GetOptionCount()));
        }
      }
      // Double check that this is the case in case of randomization on init
      if (ShuffleRewards.Is(REWARDSHUFFLE_END_OF_DUNGEON)) {
        LinksPocketItem.SetSelectedIndex(LINKSPOCKETITEM_DUNGEON_REWARD);
      }
    }
    else {
      for (size_t i=1; i < shuffleOptions.size(); i++) {
        shuffleOptions[i]->Unhide();
      }
    }

    // Dungeon Shuffle Settings
    if (RandomizeDungeon) {
      // Skip RandomizeDungeon Option
      for (size_t i=1; i < shuffleDungeonItemOptions.size(); i++) {
        shuffleDungeonItemOptions[i]->Hide();
        //randomize options
        if (selectOptions) {
          shuffleDungeonItemOptions[i]->SetSelectedIndex(Random(0,shuffleDungeonItemOptions[i]->GetOptionCount()));
        }
      }
    }
    else {
      for (size_t i=1; i < shuffleDungeonItemOptions.size(); i++) {
        shuffleDungeonItemOptions[i]->Unhide();
      }
    }

    //resolve any settings that need to change
    if (selectOptions) {
      ForceChange(0, nullptr);
    }*/
  }

  //eventual settings
  bool ShuffleSpecialIndoorEntrances    = false;

  template <typename colorsArray>
  static void ChooseFinalColor(const Option& cosmeticOption, std::string& colorStr, const colorsArray& colors) {
    if (cosmeticOption.Is(CUSTOM_COLOR)) {
      colorStr = GetCustomColor(cosmeticOption.GetSelectedOptionText());
    } else if (cosmeticOption.Is(RANDOM_CHOICE)) {
      colorStr = colors[rand() % colors.size()]; //use default rand to not interfere with seed
    } else if (cosmeticOption.Is(RANDOM_COLOR)) {
      colorStr = RandomColor();
    } else {
      colorStr = colors[cosmeticOption.GetSelectedOptionIndex() - NON_COLOR_COUNT];
    }
  }

  //Function to update cosmetics options depending on choices
  static void UpdateCosmetics() {
    // Human first, for the forms that use the same color.
    for (size_t i = 0; i < tunicColorOptions.size(); i++) {
      if (tunicColorOptions[i]->Is(TUNIC_SAME_AS_HUMAN)) {
        finalTunicColors[i] = finalTunicColors[0];
      } else {
        ChooseFinalColor(*tunicColorOptions[i], finalTunicColors[i], tunicColors);
      }
    }
  }

  bool IsTunicColorOption(const Option* option) {
    return std::find(tunicColorOptions.begin(), tunicColorOptions.end(), option) != tunicColorOptions.end();
  }

  // The color a tunic color option shows, or false when it's picked at random.
  bool TunicColorPreview(const Option* option, std::string& hexStr) {
    if (option->Is(TUNIC_SAME_AS_HUMAN)) {
      option = &HumanTunicColor;
    }
    if (option->Is(RANDOM_CHOICE) || option->Is(RANDOM_COLOR)) {
      return false;
    }
    if (option->Is(CUSTOM_COLOR)) {
      hexStr = GetCustomColor(option->GetSelectedOptionText());
    } else {
      hexStr = tunicColors[option->GetSelectedOptionIndex() - NON_COLOR_COUNT];
    }
    return true;
  }
  //Function to set flags depending on settings
  void UpdateSettings() {

    RandomizeAllSettings(true); //now select any random options instead of just hiding them

    //shuffle the dungeons 
   /* auto dungeons = dungeonList;
    if (SetDungeonTypes) {
        u8 dungeonCount = 0;
        for (size_t i = 0; i < dungeons.size(); i++) {
            dungeonOptions[i]->Value<u8>());
        }
    }*/
    UpdateCosmetics();

    //If vanilla logic, we want to set all settings which unnecessarily modify vanilla behavior to off
    if (Logic.Is((u8)LogicSetting::LOGIC_VANILLA)) {
      SetDefaultSettings();
      ShuffleMainInventory.SetSelectedIndex(0);
      ShuffleMasks.SetSelectedIndex(0);
      ShuffleTransformation.SetSelectedIndex(0);
      ShufflePiecesOfHeart.SetSelectedIndex(0);
      RemoveDoubleDefense.SetSelectedIndex(0);
      ShuffleHeartContainers.SetSelectedIndex(0);
    }
    Music::ShuffleSequences();
    SFX::ShuffleSoundEffects();

    CustomMusic::Reset();
    if (CustomMusic) {
      CustomMusic::Assign(static_cast<bool>(CustomMusicOnly));
    }
  }
  
  bool GenerateSpoilerLogFile() {
    return SpoilerLog.Is((u8)SpoilerLogSetting::SPOILERLOG_GENERATE_HIDE) ||
           SpoilerLog.Is((u8)SpoilerLogSetting::SPOILERLOG_GENERATE_SHOW);
  }

  bool ShowIngameSpoilers() {
    return SpoilerLog.Is((u8)SpoilerLogSetting::SPOILERLOG_GENERATE_SHOW) ||
           SpoilerLog.Is((u8)SpoilerLogSetting::SPOILERLOG_NO_LOG_SHOW);
  }

  //If this is an option menu, return th options
  //Else, recursively call each sub menu of this sub menu
  const std::vector<Menu*> GetMenusRecursive(Menu* menu) {
    std::vector<Menu*> menus;
    if (menu->mode == OPTION_SUB_MENU) {
      menus.push_back(menu);
      for (const Option* option : *menu->settingsList) {
        if (option->GetSubMenu() != nullptr) {
          std::vector<Menu*> foundMenus = GetMenusRecursive(option->GetSubMenu());
          menus.insert(menus.end(), foundMenus.begin(), foundMenus.end());
        }
      }
    } else if (menu->mode == SUB_MENU) {
        for (Menu* subMenu : *menu->itemsList) {
          std::vector<Menu*> foundMenus = GetMenusRecursive(subMenu);
          menus.insert(menus.end(), foundMenus.begin(), foundMenus.end());
        }
    }
    return menus;
  }

  //Recursively look through each menu from the main menu to get all settings
  const std::vector<Menu*> GetAllOptionMenus() {
    std::vector<Menu*> allMenus;
    for (Menu* menu : Settings::mainMenu) {
      std::vector<Menu*> foundMenus = GetMenusRecursive(menu);
      allMenus.insert(allMenus.end(), foundMenus.begin(), foundMenus.end());
    }
    return allMenus;
  }

 //we dont want users to select the same values for multiple inputs, so check if any of the selected options match
 //multiple options can be index 0 or Default as this won't cause issues in game.
  bool CheckCustomButtons() {
    // CitraPrint("Checking Custom Buttons in function");
    u8 mapButtonValue = CustomMapButton.Value<u8>();
    u8 itemButtonValue = CustomItemsButton.Value<u8>();
    u8 maskButtonValue = CustomMasksButton.Value<u8>();
    u8 notebookButtonValue = CustomNotebookButton.Value<u8>();
    u8 spoilerButtonValue = IngameSpoilersButton.Value<u8>();

    //If an option is not set to Default (0) then check if it matches any other selections
    //If it does match return false unless the value it's matching is Default (0)
    if (mapButtonValue != 0)
    {
      if (mapButtonValue == itemButtonValue && itemButtonValue != 0) {
       return false;
      } 
      if (mapButtonValue == maskButtonValue && maskButtonValue != 0) {
        return false;
      } 
      //if notebook button is not default make sure they dont match && if notebook button IS default then make sure map button isnt Start
      if (mapButtonValue == notebookButtonValue && notebookButtonValue != 0) {
        return false;
      }
      if (mapButtonValue == 1 && notebookButtonValue == 0) {
        return false;
      }
      //If spoiler button is not default make sure they dont match & if spoiler button IS default then make sure map button isnt Select
      if (mapButtonValue == spoilerButtonValue && spoilerButtonValue != 0) {
        return false;
      }
      if (mapButtonValue == 2 && spoilerButtonValue == 0 ) {
            return false;
        }
    }
    
    if (itemButtonValue != 0)
    {
      if (itemButtonValue == mapButtonValue && mapButtonValue != 0) {
        return false;
      } 
      if (itemButtonValue == maskButtonValue && maskButtonValue != 0) {
        return false;
      }
      //if notebook button is not default make sure they dont match && if notebook button IS default then make sure map button isnt Start
      if (itemButtonValue == notebookButtonValue && notebookButtonValue != 0) {
       return false;
      }
      if (itemButtonValue == 1 && notebookButtonValue == 0) {
        return false;
      }
      //If spoiler button is not default make sure they dont match & if spoiler button IS default then make sure map button isnt Select
      if (itemButtonValue == spoilerButtonValue && spoilerButtonValue != 0) {
        return false;
      }
      if (itemButtonValue == 2 && spoilerButtonValue == 0) {
        return false;
      }
    }

    if (maskButtonValue != 0)
    {
      if (maskButtonValue == mapButtonValue && mapButtonValue != 0) {
        return false;
      }
      if (maskButtonValue == itemButtonValue && itemButtonValue != 0) {
        return false;
      }
      //if notebook button is not default make sure they dont match && if notebook button IS default then make sure map button isnt Start
      if (maskButtonValue == notebookButtonValue && notebookButtonValue != 0) {
        return false;
      }
      if (maskButtonValue == 1 && notebookButtonValue == 0) {
        return false;
      }
      //If spoiler button is not default make sure they dont match & if spoiler button IS default then make sure map button isnt Select
      if (maskButtonValue == spoilerButtonValue && spoilerButtonValue != 0) {
        return false;
      }
      if (maskButtonValue == 2 && notebookButtonValue == 0) {
        return false;
      }
    }

    if (notebookButtonValue != 0)
    {
      if (notebookButtonValue == mapButtonValue && mapButtonValue != 0) {
        return false;
      }
      if (notebookButtonValue == itemButtonValue && itemButtonValue != 0) {
        return false;
      }
      if (notebookButtonValue == maskButtonValue && maskButtonValue != 0) {
        return false;
      }
      if (notebookButtonValue == spoilerButtonValue && spoilerButtonValue != 0) {
        return false;
      }
      //If notebook button is not default make sure it its not Select to cover default spoilerButton
      if (notebookButtonValue == 2 && spoilerButtonValue == 0) {
        return false;
      }
    }

    if (spoilerButtonValue != 0)
    {
      if (spoilerButtonValue == mapButtonValue && mapButtonValue != 0) {
        return false;
      }
      if (spoilerButtonValue == itemButtonValue && itemButtonValue != 0) {
        return false;
      }
      if (spoilerButtonValue == maskButtonValue && maskButtonValue != 0) {
        return false;
      }
      if (spoilerButtonValue == notebookButtonValue && notebookButtonValue != 0) {
        return false;
      }
      //If spoiler button is not default make sure its not Start to cover default NotebookButton
      if (spoilerButtonValue == 1 && notebookButtonValue == 0) {
        return false;
      }
    }
    //if none of the buttons match return true.
      return true;
  }

  
} // namespace Settings