#include "setting_descriptions.hpp"


/*------------------------------                                                           
|            LOGIC             |                            *SCREEN WIDTH*
------------------------------*/       /*--------------------------------------------------*/
string_view logicGlitchless           = "No glitches are required, but may require some\n" //
                                        "minor tricks. Add minor tricks to consider for\n" //
                                        "logic in Logical Tricks.";                        //
string_view logicGlitched             = "The glitches you enable at the set difficulty\n"  //
                                        "or below may be required.\n"                      //
                                        "\n"                                               //
                                        "In development, but still usable.";               //
string_view logicNoLogic              = "Maximize randomization, All locations are\n"      //
                                        "considered available. MAY BE IMPOSSIBLE TO BEAT.";//
string_view logicVanilla              = "For those who want to play the game normally but\n"
                                        "with the improvements of the randomizer. All\n"   //
                                        "locations will contain their vanilla items. This\n"
                                        "supercedes all item shuffle, logic, hint, and\n"  //
                                        "item pool settings. You can still use non-vanilla\n"
                                        "world settings such as entrance shuffle, \n"      //
                                        "but the game may require glitches to complete\n"  //
                                        "if you do.";                             //
/*------------------------------                                                           //
|   ALL LOCATIONS REACHABLE    |                                                           //
------------------------------*/                                                           //
string_view locationsReachableDesc    = "When this options is enabled, the randomizer will\n"
                                        "guarantee that every item is obtainable and every\n"
                                        "location is reachable. When disabled, only\n"     //
                                        "required items and locations to beat the game\n"  //
                                        "will be guaranteed reachable.";                   //
/*------------------------------                                                           //
|  DETAILED LOGIC EXPLANATIONS |                                                           //
------------------------------*/                                                           //
string_view ToggleLogicNoneDesc       = "These are not implemented yet come back soon!.";  //
string_view ToggleLogicNoviceDesc     = "These are not implemented yet come back soon!.";  //
string_view ToggleLogicIntermediateDesc="These are not implemented yet come back soon!.";  //
string_view ToggleLogicExpertDesc     = "These are not implemented yet come back soon!.";  //
string_view ToggleGlitchesNoneDesc       = "These are not implemented yet come back soon!.";  //
string_view ToggleGlitchesNoviceDesc     = "These are not implemented yet come back soon!.";  //
string_view ToggleGlitchesIntermediateDesc="These are not implemented yet come back soon!.";  //
string_view ToggleGlitchesExpertDesc     = "These are not implemented yet come back soon!.";  //
/*------------------------------                                                           //
|     START WITH CONSUMABLES   |                                                           //
------------------------------*/                                                           //
string_view startWithConsumablesDesc  = "Start the game with maxed out Deku Nuts.";        //
                                                                                           //
                                                                                           //
/*------------------------------                                                           //
|     START WITH MAX RUPEES    |                                                           //
------------------------------*/                                                           //
string_view startWithMaxRupeesDesc    = "Start the game with a full wallet.\n"             //
                                        "Wallet upgrades will also fill the wallet.";      //
                                                                                           //
/*------------------------------                                                           //
|    DUNGEON RANDOMIZE         |                                                           //
------------------------------*/                                                           //
string_view dungeonRandomize          = "Randomize all Dungeon Settings";                  //
/*------------------------------                                                           //
|      ENTRANCE SETTINGS       |                                                           //
------------------------------*/                                                           //
string_view entranceSettingsDesc        = "Choose which entrances are shuffled.";           //
/*------------------------------                                                           //
|   RANDOM ENTRANCE SETTINGS   |                                                           //
------------------------------*/                                                           //
string_view randomEntranceSettingsDesc  = "Picks each entrance setting at random for\n"    //
                                          "every seed.";                                   //
/*------------------------------                                                           //
|    SHUFFLE DUNGEON ENTRANCES |                                                           //
------------------------------*/                                                           //
string_view shuffleDungeonEntrancesDesc = "Shuffles Dungeon Entrances amongst themselves"; //
/*------------------------------                                                           //
|     SHUFFLE BOSS ENTRANCES   |                                                           //
------------------------------*/                                                           //
string_view shuffleBossEntrancesDesc    = "Shuffles which boss is behind each temple's\n"  //
                                          "boss door.";                                    //
/*------------------------------                                                           //
|   SHUFFLE INTERIOR ENTRANCES |                                                           //
------------------------------*/                                                           //
string_view interiorEntrancesOffDesc    = "Interior entrances are not shuffled.";          //
string_view interiorEntrancesSimpleDesc = "Shuffles houses, minigames, the Milk Bar and\n" //
                                          "the Zora Hall rooms amongst themselves.";       //
string_view interiorEntrancesAllDesc    = "Also shuffles both doors of the Stock Pot Inn\n"//
                                          "and the Observatory. Each door leads \n"        //
                                          "somewhere different.";                          //
/*------------------------------                                                           //
|    SHUFFLE SHOP ENTRANCES    |                                                           //
------------------------------*/                                                           //
string_view shopEntrancesOffDesc        = "Shop entrances are not shuffled.";              //
string_view shopEntrancesThemselvesDesc = "Shuffles the Trading Post, Bomb Shop,\n"        //
                                          "Curiosity Shop, Potion Shop, Goron Shop and\n"  //
                                          "Zora Shop amongst themselves.";                 //
string_view shopEntrancesInteriorsDesc  = "Adds the shops to the interior entrances,\n"    //
                                          "so a shop can be behind any of those doors.";   //
/*------------------------------                                                           //
|  SHUFFLE FOUNTAIN ENTRANCES  |                                                           //
------------------------------*/                                                           //
string_view fountainEntrancesOffDesc    = "Great Fairy fountains are not shuffled.";       //
string_view fntEntrancesSelfDesc        = "Shuffles the five Great Fairy fountains\n"      //
                                          "amongst themselves.";                           //
string_view fntEntrancesIntDesc         = "Adds the fountains to the interior\n"           //
                                          "entrances, so a fountain can be behind any\n"   //
                                          "of those doors.";                               //
/*------------------------------                                                           //
|   SHUFFLE CLOCK TOWER DOOR   |                                                           //
------------------------------*/                                                           //
string_view shuffleCTEntDesc            = "Adds interior clock tower entrance to the \n"   //
                                          "pool, no effect if no interiors are shuffled."; //
/*------------------------------                                                           //
|   SHUFFLE GROTTO ENTRANCES   |                                                           //
------------------------------*/                                                           //
string_view shuffleGrottoEntrancesDesc  = "Shuffles the grottos found in holes amongst\n"  //
                                          "themselves. The Deku Palace garden\n"           //
                                          "grottos are not included.";                     //
/*------------------------------                                                           //
|    SHUFFLE SPECIAL AREAS     |                                                           //
------------------------------*/                                                           //
string_view shuffleSpecialAreaEntDesc   = "Shuffles Pirates' Fortress, both spider\n"      //
                                          "houses, Secret Shrine, Lens of Truth Cave,\n"   //
                                          "Beneath the Well, Ikana Castle, the Ikana\n"    //
                                          "graves, Pinnacle Rock, Sharp's Cave, Goron\n"   //
                                          "Racetrack, and the Deku Butler and Beaver\n"    //
                                          "races.";                                        //
/*------------------------------                                                           //
|     SHUFFLE MOON TRIALS      |                                                           //
------------------------------*/                                                           //
string_view moonTrialEntOffDesc         = "The Moon trials are not shuffled.";             //
string_view moonTrialEntSelfDesc        = "Shuffles the four Moon trials amongst\n"        //
                                          "themselves. Each child still asks for its\n"    //
                                          "usual number of masks.";                        //
string_view moonTrialEntSpclDesc        = "Adds the Moon trials to the special areas.\n"   //
                                          "A child may send you to one of those areas.";   //
/*------------------------------                                                           //
|     SHUFFLE PIRATE ROOMS     |                                                           //
------------------------------*/                                                           //
string_view shufflePirateRoomEntDesc    = "Shuffles the five front doors of the rooms\n"   //
                                          "inside Pirates' Fortress. Their back doors\n"   //
                                          "still lead to the fortress.";                   //
/*------------------------------                                                           //
| SHUFFLE OVERWORLD ENTRANCES  |                                                           //
------------------------------*/                                                           //
string_view shuffleOverworldEntDesc     = "Shuffles the borders between outdoor areas,\n"  //
                                          "including those inside Clock Town. Going back\n"//
                                          "always returns you to where you came from.";    //
/*------------------------------                                                           //
|     MIX ENTRANCE POOLS       |                                                           //
------------------------------*/                                                           //
string_view mixEntPoolsOffDesc          = "Shuffles each kind of entrance separately.";    //
string_view mixEntPoolsIndoorsDesc      = "Mixes the indoor entrances you shuffle. A\n"    //
                                          "shop door may lead to a dungeon. Bosses stay\n" //
                                          "separate.";                                     //
string_view mixEntPoolsAllDesc          = "Mixes every entrance you shuffle. A shop door\n"//
                                          "may lead outside. Bosses stay separate, as do\n"//
                                          "shops and fountains set to Themselves.";        //
/*------------------------------                                                           //
|      BOMBCHUS IN LOGIC       |                                                           //
------------------------------*/                                                           //
string_view bombchuInLogicDesc          = "**OPTION CURRENTLY WIP**\n"                     //
                                        "Adds Bombchus into logic (You may need to use \n" //
                                        "bombchus instead of bombs to reach locations.";   //
/*------------------------------                                                           //
|      ITEM DROP SETTINGS      |                                                           //
------------------------------*/                                                           //
string_view ammoDropDesc              = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Enables or disables ammo drops";                  //
string_view heartDropDesc             = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Enables or disables heart drops";                 //
/*------------------------------                                                           //
|    SHUFFLE CHESTS            |                                                           //
------------------------------*/                                                           //
string_view shuffleChestItemsVanilla  = "Sets Chest Items to Vanilla Locations"            //
                                        "Does not include Captain's Hat, Giants Mask or"   //
                                        "the two chests on the Moon";                      //
string_view shuffleChestItemsRandom   = "Adds Chest Items to the pool to be randomized"    //
                                        "Does not include Captain's Hat, Giants Mask or "  //
                                        "the two chests on the Moon";                      //
                                                                                           //
/*------------------------------                                                           //
|    SHUFFLE CHESTS            |                                                           //
------------------------------*/                                                           //
string_view shuffleBombersNotebookDesc = "Shuffle Bomber's Notebook.";                    //
/*------------------------------                                                           //
|    SHUFFLE MASKS             |                                                           //
------------------------------*/                                                           //
string_view shuffleMasksVanilla       = "Sets Masks to Vanilla Locations";                 //
                                                                                           //
string_view shuffleMasksRandom        = "Adds Masks to the pool to be randomized";         //
                                                                                           //
/*------------------------------                                                           //
|    SHUFFLE TRADE ITEMS       |                                                           //
------------------------------*/                                                           //
string_view shuffleTradeItemsDesc     = "Shuffle Anju & Kafei Quest Items\n"               //
                                        "Includes Both Letters, Room Key, Pendant and Both\n"//
                                        "Both Kafei Mask & Couples Mask";                  //
                                                                                           //   
/*------------------------------                                                           //
|    SHUFFLE TINGLE MAPS       |                                                           //
------------------------------*/                                                           //
string_view shuffleTingleMapsDesc     = "Shuffle Tingle Maps";                             //
                                                                                           //
                                                                                           //
/*------------------------------                                                           //
|    SHUFFLE HEART CONTAINERS  |                                                           //
------------------------------*/                                                           //
string_view shufflePiecesOfHeartDesc  = "Shuffle Piece of Hearts";                         //
                                                                                           //
string_view shuffleHeartContainersDesc= "Shuffle Heart Containers";                        //                                                                    
/*------------------------------                                                           //
|    ITEM POOL OPTIONS         |                                                           //
------------------------------*/                                                           //
string_view shuffleMainInventoryDesc  = "Shuffle Main Inventory Items\n"                   //
                                        "This includes 2 Swords, 3 Bow/Quivers, 3 BombBags,\n"
                                        "Powder Kegs, PictoBox, Lens of Truth, Hookshot, \n"
                                        "7 Bottles, Mirror Shield, 2 Wallets Upgrades, \n" //
                                        "Magic Beans and Fire, Ice, and Light Arrows";     //
                                                                                           //   
string_view shuffleTransformationDesc = "Shuffles Deku, Goron, and Zora Masks";            //
string_view shuffleFierceDeityDesc    = "Shuffles Fierce Deity Mask";                      //
string_view shuffleMoonItemsDesc      = "Shuffles Items from the Moon into the pool\n"     //
                                        "Includes 4 Pieces of Heart, and 2 junk items";    //
string_view extraMinigamesDesc        = "Adds Extra Minigame checks to the pool\n"         //
                                        "Includes Honey and Darling , Deku Playground\n"   //
                                        "Days 1 and 2, all forms in Treasure Chest Shop,\n"//
                                        "Lottery Days 1, 2, and 3. ";                      //
string_view extraChecksDesc           = "Adds Extra Item Locations to the item pool\n"     //
                                        "Includes Zora Cape Jars Minigame, Zora Hall Stage Lights, \n"//
                                        "Good and Bad Pictures of Lulu.";                  //
/*------------------------------                                                           //
|      MAPS AND COMPASSES      |                                                           //
------------------------------*/                                                           //
string_view mapCompassStartWith       = "Maps and Compasses are given to you from the\n"   //
                                        "start. This will add a small amount of money and\n"
                                        "refill items to the pool.";                       //
string_view mapCompassVanilla         = "Maps and Compasses will appear in their vanilla\n"//
                                        "locations.";                                      //
string_view mapCompassOwnDungeon =      "Maps and Compasses can only appear in their\n"    //
                                        "respective dungeon.";                             //
string_view mapCompassAnyDungeon      = "Maps and Compasses can only appear in a dungeon,\n"//
                                        "but not necessarily the dungeon they are for.";   //
string_view mapCompassOverworld       = "Maps and Compasses can only appear outside of\n"  //
                                        "dungeons.";                                       //
string_view mapCompassAnywhere        = "Maps and Compasses can appear anywhere in the\n"  //
                                        "world.";                                          //
/*------------------------------                                                           //
|         SMALL KEYS           |                                                           //
------------------------------*/                                                           //
string_view smallKeyStartWith         = "Small Keys are given to you from the start so you\n"
                                        "won't have to worry about locked doors. An easier\n"
                                        "mode.";                                           //
string_view smallKeyVanilla           = "Small Keys will appear in their vanilla locations.";//
string_view smallKeyOwnDungeon        = "Small Keys can only appear in their respective\n" //
                                        "dungeon. ";                                       //
string_view smallKeyAnyDungeon        = "Small Keys can only appear inside of any dungeon,\n"
                                        "but won't necessarily be in the dungeon that the\n"
                                        "key is for. A difficult mode since it is more\n"  //
                                        "likely to need to enter a dungeon multiple times.";
string_view smallKeyOverworld         = "Small Keys can only appear outside of dungeons.\n"//
                                        "You may need to enter a dungeon multiple times to\n"
                                        "gain items to access the overworld locations with\n"
                                        "the keys required to finish a dungeon.";          //
string_view smallKeyAnywhere          = "Small Keys can appear anywhere in the world. A\n" //
                                        "difficult mode since it is more likely to need to\n"
                                        "enter a dungeon multiple times.";                 //
/*------------------------------                                                           //
|          BOSS KEYS           |                                                           //
------------------------------*/                                                           //
string_view bossKeyStartWith          = "Boss Keys are given to you from the start so you\n"
                                        "won't have to worry about boss doors. An easier\n"//
                                        "mode.";                                           //
string_view bossKeyVanilla            = "Boss Keys will appear in their vanilla locations.";//
string_view bossKeyOwnDungeon         = "Boss Keys can only appear in their respective\n"  //
                                        "dungeon.";                                        //
string_view bossKeyAnyDungeon         = "Boss Keys can only appear inside of any dungeon,\n"
                                        "but won't necessarily be in the dungeon that the\n"
                                        "key is for. A difficult mode since it is more\n"  //
                                        "likely to need to enter a dungeon multiple times.";
string_view bossKeyOverworld          = "Boss Keys can only appear outside of dungeons.\n" //
                                        "You may need to enter a dungeon without the boss\n"
                                        "key to get items required to find the key in the\n"
                                        "overworld.";                                      //
string_view bossKeyAnywhere           = "Boss Keys can appear anywhere in the world. A\n"  //
                                        "difficult mode since it is more likely to need to\n"
                                        "enter a dungeon multiple times.";                 //
/*------------------------------                                                           //
|       STRAY FAIRIES          |                                                           //
------------------------------*/                                                           //
string_view fairyVanilla              = "Stray Fairies will appear in their \n"            //
                                        "vanilla locations.";                              //
string_view fairyStartWith            = "Stray Fairies are given to you from the start so \n"
                                        "won't have to worry about collecting them.\n"     //
                                        "An easier mode.";                                 //
string_view fairyOwnDungeon           = "Stray Fairies can only appear in their respective\n"
                                        "dungeon.";                                        //
string_view fairyAnyDungeon           = "Stray Fairies can only appear inside of any dungeon\n"
                                        "but won't necessarily be in the dungeon that they\n"
                                        "are supposed to be found in.";                    //
string_view fairyOverworld            = "Stray Fairies can only appear outside of dungeons";
string_view fairyAnywhere             = "Stray Fairies can appear anywhere in the world."; //
string_view shuffleCTStrayDesc        = "Shuffle the Clock Town Stray Fairy";              //
/*------------------------------                                                           //
|   SHUFFLE DUNGEON REWARDS    |                                                           //
------------------------------*/                                                           //
string_view shuffleRewardsEndOfDungeon = "Boss Remains will be given as\n"                 //
                                         "rewards for beating dungeons.\n";                //
                                                                                           //
string_view shuffleRewardsAnyDungeon  = "Boss Remains can only appear inside of dungeons.\n"; 
                                                                                           //
string_view shuffleRewardsOverworld   = "Boss Remains can only appear outside of dungeons.\n"; 
                                                                                           //
string_view shuffleRewardsAnywhere    = "Boss Remains can appear anywhere.\n";             //  
                                                                                           //
/*------------------------------                                                           //
|      SHUFFLE MAGIC BEANS     |                                                           //
------------------------------*/                                                           //
string_view magicBeansDesc            = //"**OPTION CURRENTLY WIP**\n"                       //
                                        "Bean Seller's free sample bean will be randomized.\n\n"
                                        "He will still sell refills, but only after\n"     //
                                        "a randomized bean has been found.\n\n"            //
                                        "Please note: every bean is worth 20 beans\n"      //
                                        "regardless of this being enabled.";               //
/*------------------------------                                                           //
|     SHUFFLE KOKIRI SWORD     |                                                           //
------------------------------*/                                                           //
string_view kokiriSwordDesc           = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Enabling this shuffles the Kokiri Sword into the\n"
                                        "item pool.\n"                                     //
                                        "\n"                                               //
                                        "This will leave you quite vulnerable without any\n"
                                        "way to attack until an item is found";            //
                                                                                           //
string_view shuffleStartShield       = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Shuffles your starting shield into the pool";      //
/*------------------------------                                                           //
| SHUFFLE GREAT FAIRY REWARDS  |                                                           //
------------------------------*/                                                           //
string_view shuffleGFVanilla          = "Great Fairy Rewards will be Vanilla";             //
string_view shuffleGFSelf             = "Great Fairy Rewards will be shuffled among \n"    //
                                        "other Great Fairy Locations";                     //
string_view shuffleGFAnywhere         = "Great Fairy Rewards can be anywhere";             //
/*------------------------------                                                           //
|       SHUFFLE MERCHANTS      |                                                           //
------------------------------*/                                                           //
string_view shuffleMerchantsDesc      = "Shuffles Deku Scrub Merchant Items into the Pool";//
/*------------------------------                                                           //
|       SKIP EPONA RACE        |                                                           //
------------------------------*/                                                           //
string_view skipEponaRaceDesc         = "*OPTION CURRENTLY WIP**\n"                        //
                                        "Skips the race to keep Epona";                    //
/*------------------------------                                                           //
|    RAZOR SWORD DURABILITY    |                                                           //
------------------------------*/                                                           //
string_view rsDurabilityVanilla       = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Keeps the Razor Sword's Durability vanilla";      //
string_view rsDurabilityInf           = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Makes the Razor Sword never break";               //
/*------------------------------                                                           //
|         TRIAL SKIPS          |                                                           //
------------------------------*/                                                           //
string_view odolwaTrialSkipDesc       = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Skips the Odolwa Trial on the Moon";              //
string_view gohtTrialSkipDesc         = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Skips the Gyorg Trial on the Moon";               //
string_view gyorgTrialSkipDesc        = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Skips the Gyorg Trial on the Moon";               //
string_view twinmoldTrialSkipDesc     = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Skips the Twinmold Trial on the Moon";            //
/*------------------------------                                                           //
|   PROGRESSIVE GILDED SWORD   |                                                           //
------------------------------*/                                                           //
string_view progressiveGildedSwordDesc = "**OPTION CURRENTLY WIP**\n"                      //
                                        "Sets the Gilded Sword to progressive or not";     //
/*------------------------------                                                           //
|        STARTING SPIN         |                                                           //
------------------------------*/                                                           //
string_view startingSpinDesc          = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Sets the spin attack to be upgraded or not \n"    //
                                        "setting to vanilla adds the upgrade to the pool"; //
/*------------------------------                                                           //
|         SONG SHUFFLE         |                                                           //
------------------------------*/                                                           //
string_view songsSongLocations        = "Songs will only appear at locations that normally\n"
                                        "teach songs.";                                    //
string_view songsDungeonRewards       = "Songs appear at the end of dungeons. For major\n" //
                                        "dungeons, they will be at the boss heart container"
                                        "location. ";                                      //
string_view songsAllLocations         = "Songs can appear in any location.";               //
string_view songsVanilla              = "Songs will not be randomized";                    // 
string_view shuffleSoaringVanilla     = "Sets Song of Soaring to its Vanilla Location";    //
string_view shuffleSoaringRandom      = "Randomizes Song of Soaring";                      //
string_view songTimeVanilla           = "Start With Song of Time. \n"                      //
                                        "The Song of Time Location not be randomized.";    //
string_view songTimeRandom            = "Shuffles the Song of Time into the item pool.\n"  //
                                        "This will require finding the song before being\n"//
                                        "able to restart the cycle";                       //
/*------------------------------                                                           //
|     GOSSIP STONE HINTS       |                                                           //
------------------------------*/                                                           //
string_view gossipStonesHintsDesc     = "Gossip Stones can be made to give hints about\n"  //
                                        "where items can be found.\n"                      //
                                        "Different settings can be chosen to decide which\n"
                                        "item is needed to speak to Gossip Stones. Choosing"
                                        "to stick with the Mask of Truth will make the\n"  //
                                        "hints very difficult to obtain.\n"                //
                                        "Hints for 'on the way of the hero' are locations\n"
                                        "that contain items that are required to beat the\n"
                                        "game.";                                           //
                                                                                           //
/*------------------------------                                                           //
|        CLEARER HINTS         |                                                           //
------------------------------*/                                                           //
string_view clearerHintsDesc          = "The hints provided by Gossip Stones will be very\n"
                                        "direct if this option is enabled.";               //    
/*------------------------------                                                           //
|      HINT DISTRIBUTION       |                                                           //
------------------------------*/                                                           //
string_view uselessHintsDesc          = "Only junk hints.";                                //
string_view balancedHintsDesc         = "Recommended hint spread.";                        //
string_view strongHintsDesc           = "More useful hints.";                              //
string_view veryStrongHintsDesc       = "Many powerful hints.";                            //
                                                                                           //
/*------------------------------                                                           //
|    CHANGE OVERWORLD SPIRTES  |                                                           //
------------------------------*/                                                           //
string_view changeOverworldItemsDesc  = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Changes the appearance of of freestanding items\n"//
                                        "to match the contents of the randomized item.\n"  //
                                        "Items retain original appearance when set to off";//
/*------------------------------                                                           //
|          SPOILER LOG         |                                                           //
------------------------------*/                                                           //
string_view spoilerLogGenerateHideDesc = "Writes the spoiler log to the SD card. In game,\n"//
                                        "the spheres page is hidden and a location's\n"    //
                                        "item only shows once it has been found.\n"        //
                                        "Switch with Spoilers in the in-game Options.";    //
string_view spoilerLogGenerateShowDesc = "Writes the spoiler log to the SD card. In game,\n"//
                                        "every item and the spheres page are shown.\n"     //
                                        "Switch with Spoilers in the in-game Options.";    //
string_view spoilerLogNoLogHideDesc   = "No spoiler log file is written. In game, the\n"   //
                                        "spheres page is hidden and a location's item\n"   //
                                        "only shows once it has been found.\n"             //
                                        "Switch with Spoilers in the in-game Options.";    //
string_view spoilerLogNoLogShowDesc   = "No spoiler log file is written. In game, every\n" //
                                        "item and the spheres page are shown.\n"           //
                                        "Switch with Spoilers in the in-game Options.";    //
string_view compassShowWotHDesc       = "Getting a Dungeon's Compass will show if the\n"   //
                                        "Dungeon is WotH";                                 //
/*------------------------------                                                           //
|      MENU OPENING BUTTON     |                                                           //
------------------------------*/                                                           //
string_view menuButtonDesc            = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Choose which button will bring up the Dungeon\n"  //
                                        "Information Menu. You can also use the menu to\n" //
                                        "buffer frame perfect inputs if you choose D-Pad"; //
                                                                                           //
                                                                                           //
/*------------------------------                                                           //
|    RANDOM TRAP DAMAGE TYPE   |                                                           //
------------------------------*/                                                           //
string_view randomTrapDmgDesc         = "**OPTION CURRENTLY WIP**\n"                       //
                                        "All traps will be the base game ice trap";        //
                                                                                           //
string_view basicTrapDmgDesc          = "**OPTION CURRENTLY WIP**\n"                       //
                                        "All alternative traps will cause a small damage\n"//
                                        "and no other negative effects";                   //
                                                                                           //
string_view advancedTrapDmgDesc       = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Some chest traps will burn your Deku Shield or\n" //
                                        "cause a lot of damage (with one-hit protection)"; //
                                                                                           //
/*------------------------------                                                           //
|          ITEM POOL           |                                                           //
------------------------------*/                                                           //
string_view itemPoolPlentiful         = "In addition to the regular pool:\n"               //
                                        "- A duplicate for each major item and upgrade;\n" //
                                        "- A duplicate for each mask;\n"                   //
                                        "- A duplicate for each key;\n"                    //
                                        "- Heart Containers replace most Pieces of Heart.\n\n"
                                        "This will force enable Shuffle Piece of Heart.";  //
string_view itemPoolBalanced          = "Original item pool.";                             //
string_view itemPoolScarce            = "Some excess items are removed, including health\n"//
                                        "upgrades.";                                       //
string_view itemPoolMinimal           = "Most excess items are removed.";                  //
                                                                                           //
/*------------------------------                                                           //
|          ICE TRAPS           |                                                           //
------------------------------*/                                                           //
string_view iceTrapsOff               = "All Ice Traps are removed.\n"                     //
                                        "This is the same as Vanilla as the base game\n"   // 
                                        "Does not have any Ice Traps.";                    //
string_view iceTrapsExtra             = "Chance to add Ice Traps when junk items are\n"
                                        "added to the item pool.";                          //
string_view iceTrapsMayhem            = "All added junk items will be Ice Traps.";         //
string_view iceTrapsOnslaught         = "All junk items will be replaced by Ice Traps, even"
                                        "those in the base pool.";                         //
string_view iceTrapTypesDesc          = "Adds extra Ice Trap types."                       //
                                        "Trap type is randomized each time it's triggered.";//
/*------------------------------                                                           //
|    REMOVE DOUBLE DEFENSE     |                                                           //
------------------------------*/                                                           //
string_view removeDDDesc              = "If set the double defense item will be removed\n" //
                                        "from the item pool for balanced and plentiful.";  //
                                                                                           //
/*------------------------------                                                           //
|     BLAST MASK COOLDOWN      |                                                           //
------------------------------*/                                                           //
string_view blastDefault              = "Sets the cooldown time on the blastmask to \n"    //
                                        "the default cooldown time of 10 seconds";         //
string_view blastInstant              = "Sets the cooldown time on the blastmask to \n"    //
                                        "have no cooldown time";                           //
string_view blastVeryShort            = "Sets the cooldown time on the blastmask to \n"    //
                                        "have an even shorter cooldown time of 3 seconds"; //
string_view blastShort                = "Sets the cooldown time on the blastmask to \n"    //
                                        "have a shorter cooldown time of 5 seconds";       //
/*------------------------------                                                           //
|   VARIOUS COMFORT SETTINGS   |                                                           //
------------------------------*/                                                           //
string_view skipMinigamePhasesDesc    = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Completing Town Archery or Swamp Archery \n"      //
                                        "on the first attempt will give\n"                 //
                                        "both rewards at once for that minigame."          //
                                        "Also skips the first beaver race.";               //
                                                                                           //
string_view fierceDeityAnywhereDesc   = "Enables the use of the Fierce Deity Mask anywhere\n"
                                        "Softlocks or crashes are possible use with caution!";//
                                                                                           //
 string_view underwaterOcarinaDesc    = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Enables the use of the ocarina while underwater.";//
 string_view fastLabFishDesc          = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Changes Lab Fish to only need to be fed one fish";//
 string_view fastBankDesc             = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Changes the Bank reward thresholds from \n"       //
                                        "200/1000/5000 to 200/500/1000.\n"                 //
                                        "Also lowers max bank storage to 1000 total";      //
 string_view fastDogRaceDesc          = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Makes the Gold Dog always win when equipped with \n"
                                        "the Mask of Truth";                               //
 string_view goodDampeRNGDesc         = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Changes Dampe's ghost flames to have two on the \n"//
                                        "ground and one up the ladder.";                   //
 string_view increasePushSpeedDesc    = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Increases the speed of pushing most \n"           //
                                        "blocks and pushable objects";                     //
 string_view fastArrowSwitchDesc      = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Enables Cycling through arrow types by pressing R\n"//
                                        "with the bow equipped and an arrow drawn";        //
 string_view fastElegyStatuesDesc     = "Speeds up the animation of the elegy of emptiness\n"
                                        "statues spawning.";                               //
 string_view skipSongReplaysDesc      = "**OPTION CURRENTLY WIP**\n"                       //
                                        "The automatic replay after you play a song will\n"//
                                        "be skipped.\n"                                    //
                                        "You can choose to keep the sfx anyway, but you\n" //
                                        "will have control of Link during it.";            //
/*------------------------------                                                           //
|        LINK'S POCKET         |                                                           //
------------------------------*/                                                           //
string_view linksPocketDefault =        "Link will start with the default inventory: \n"   //
                                        "Deku Mask, Ocarina of Time, Bombers Notebook, \n" //
                                        "Song of Healing, Kokiri Sword, and Heros Shield"; //
string_view linksPocketDungeonReward  = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Link will start with a Dungeon Reward in his "    //
                                        "inventory.";                                      //
string_view linksPocketAdvancement    = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Link will receive a random advancement item at the"
                                        "beginning of the playthrough.";                   //
string_view linksPocketAnything       = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Link will receive a random item from the item pool"
                                        "at the beginning of the playthrough.";            //
string_view linksPocketNothing        = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Link will start with a very useful green rupee."; //


/*------------------------------                                                           //
|         SHOPSANITY           |                                                           //
------------------------------*/                                                           //
string_view shopsOff                  = "All shop items will be the same as vanilla.";     //
string_view shopsOn                   = "Items in Shops will be randomized, this includes\n"//
                                        "Trading Post, Bomb Shop, Swamp Potion Shop, Goron\n"//
                                        "Village and Zora Hall Shops.";                    //
string_view shopPricesRandom         = "Shop items will have random prices.";              //
string_view shopPricesAffordable     = "Shop items will have affordable prices.";          //
/*------------------------------                                                           //
|         TOKENSANITY          |                                                           //
------------------------------*/                                                           //
string_view tokensOff                 = "GS locations will not be shuffled.";              //
string_view tokensAllTokens           = "Effectively adds 60 new locations for items to\n"//
                                        "appear.";                                         //
                                                                                           //
/*------------------------------                                                           //
|        SCRUB SHUFFLE         |                                                           //
------------------------------*/                                                           //
string_view scrubsOff                 = "Deku Scrub Purchases will not be randomized.";    //
string_view scrubsOn                  = "Deku Scrub Purchases will be randomized.";        //
/*------------------------------                                                           //
|         SHUFFLE COWS         |                                                           //
------------------------------*/                                                           //
string_view shuffleCowsDesc           = "Enabling this will let cows give you items upon\n"//
                                        "performing Epona's song in front of them. There\n"//
                                        "are 7 cows.";                                     //
                                                                                           //
/*------------------------------                                                           //
|       SHUFFLE OCARINAS       |                                                           //
------------------------------*/                                                           //
string_view ocarinasDesc              = "Setting this to No shuffles the Ocarina of Time\n"//
                                        "into the item pool."     					       //
                                        "\n"                                               //
                                        "This will require finding the Ocarina before being\n"
                                        "able to play songs or restart the cycle";         //

/*------------------------------                                                           //
|        FREE SCARECROW        |                                                           //
------------------------------*/                                                           //
string_view freeScarecrowDesc         = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Pulling out the Ocarina near a spot at which\n"   //
                                        "Pierre can spawn will do so, without needing\n"   //
                                        "the song.";                                       //


/*------------------------------                                                           //
|       DAMAGE MULTIPLIER      |                                                           //
------------------------------*/                                                           //
string_view damageMultiDesc           = "Changes the amount of damage taken.\n"            //
                                        "\n"                                               //
                                        "If set to OHKO, Link will die in one hit.";       //

/*------------------------------                                                           //
|       CHEST ANIMATIONS       |                                                           //
------------------------------*/                                                           //
string_view chestAnimDesc             = "**OPTION CURRENTLY WIP**\n"                       //
                                        "Choose if you want the slow animation to play\n"  //
                                        "if a chest contains a major item.\n";             //
                                                                                           //
/*------------------------------                                                           //
|     CHEST SIZE AND COLOR     |                                                           //
------------------------------*/                                                           //
string_view chestSizeDesc             = "This option will change the appearance of all\n"  //
                                        "regular chests depending on their contents:\n"    //
                                        "Major Items    =    Big Gold Trimmed Chests\n"    //
                                        "Lesser Items   =    Small Gold Trimmed Chests\n"  //
                                        "Boss Keys      =    Big Fancy Chests\n"           //
                                        "Small Keys     =    Small Fancy Chests";          //
                                                                                           //



/*------------------------------                                                           //
|         COLORED KEYS         |                                                           //
------------------------------*/                                                           //
string_view coloredKeysDesc           = "If set, small key models will be colored\n"       //
                                        "differently depending on which dungeon they\n"    //
                                        "can be used in. Woodfall Temple keys are green.\n"//
                                        "Snowhead Temple keys are pink. etc.";             //
string_view coloredBossKeysDesc       = "**OPTION CURRENTLY WIP**\n"                       //
                                        "If set, boss key models will be colored\n"        //
                                        "differently depending on which dungeon they can be"
                                        "used in. The Woodfall Temple boss key is green. The "
                                        "Snowhead Temple boss key is pink. etc.";          //
/*------------------------------                                                           //
|        SHUFFLE MUSIC         |                                                           //
------------------------------*/                                                           //
string_view musicRandoDesc           = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Randomize the music and fanfares in game. Tracks\n"//
                                       "only trade with their own kind: area themes,\n"    //
                                       "item fanfares, ocarina songs, ...";                //
string_view customMusicDesc          = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Replace music with .bcstm files from\n"            //
                                       "/MM3DR/Custom Music/. See the report file\n"       //
                                       "there for what was placed or rejected.";           //
string_view customMusicOnlyDesc      = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Songs may repeat so every slot with a valid\n"     //
                                       "custom song gets one. Vanilla tracks are only\n"   //
                                       "kept where no custom song fits.";                  //
string_view shuffleBGMDesc           = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Randomize area background music";                  //
string_view fanfaresOffDesc          = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Fanfares are not shuffled.";                       //
string_view onlyFanfaresDesc         = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Fanfares and ocarina songs are shuffled in\n"      //
                                       "separate pools.";                                  //
string_view fanfaresOcarinaDesc      = "**OPTION CURRENTLY WIP**\n"                        //
                                       "Fanfares and ocarina songs are shuffled together\n"//
                                       "in the same pool.";                                //
string_view shuffleOcaMusicDesc      = "**OPTION CURRENTLY WIP**\n"                        //
                                       "The music that plays back after you play an ocarina"
                                       "song is randomized";                               //
                                                                                           //
/*------------------------------                                                           //
|      RESTORATION OPTIONS     |                                                           //
------------------------------*/                                                           //
string_view fastZoraSwimDesc         = "Enables Fast Zora Swimming without magic.\n\n"     //
                                       "Slow swimming can still by accessed by\n"          //
                                       "pressing dpad up, dpad down, ZL, or holding ZR.";  //
string_view ocarinaDiveDesc          = "Enables Ocarina Diving. This also patches\n"       //
                                       "walking with ocarina from gossip stones.";         //
string_view dpadMaskDesc             = "Enables using the 3 D-Pad buttons to use\n"        //
                                       "transformation masks.\n\n"                         //
                                       "Down (south) = Deku\n"                             //
                                       "Left (west)  = Zora\n"                             //
                                       "Up   (north) = Goron\n"                            //
                                       "ZR + Up (in boss room) = Fierce Deity";            //
string_view dpadOcarinaDesc          = "Enables using D-Pad right to activate your\n"      //
                                       "ocarina.";                                         //
string_view dpadArrowDesc            = "Enables using D-Pad up to change your current\n"   //
                                       "arrow that is being used.";                        //
string_view twinmoldRestorationDesc  = "Fixes Twinmold boss fight so Red Twinmold does not\n"
                                       "regen health when it burrows.";                    //
                                                                                           //
string_view fastMaskDesc             = "Enables Fast Transformation Animations.";          //
string_view disableBotebookAnimation = "Removes all Bomber's notebook popups, even if\n"   //
                                       "you obtain or already have the Bomber's Notebook.";//
/*-------------------------------                                                          //
|   CUSTOM BUTTON MAPPING       |                                                          //
-------------------------------*/                                                          //
string_view customMapButtonDesc      = "Change the button to open the Map.\n"              //
                                       "Default is Touch Screen";                          //
string_view customItemsButtonDesc    = "Change the button to open the Items Menu\n"        //
                                       "Default is Touch Screen";                          //
string_view customMasksButtonDesc    = "Change the button to open the Masks Menu\n"        //
                                       "Default is Touch Screen";                          //
string_view customNotebookDesc       = "Change the button to open the Bomber's Notebook\n" //
                                       "Default is Start";                                 //
string_view ingameSpoilersButtonDesc = "Change the button to open the ingame Spoiler Log\n"//
                                       "Default is Select";                                //
/*-------------------------------                                                          //
|     BOMBERS MINIGAME SKIP     |                                                          //
-------------------------------*/                                                          //
string_view skipBombersMinigameDesc  = "Skip Bomber's Minigame to get the code.\n"         //
                                       "Sets the code to 12345.";                          //
/*------------------------------                                                           //
|           GLITCHES           |                                                           //
------------------------------*/                                                           //
const std::vector<string_view> GlitchDifficulties{"Novice", "Intermediate", "Advanced", "Expert", "Hero"};
/*------------------------------                                                           //
|       CUTSCENE OPTIONS       |                                                           //
------------------------------*/                                                           //
string_view skipHMSCutsceneDesc     = "Skips the initial Happy Mask Salesman's cutscenes"; //
string_view skipDarmaniCutsceneDesc = "Skips the Song of Healing Cutscene for Darmani";    //
string_view skipMikauCutsceneDesc   = "Skips the Song of Healing Cutscene for Mikau";      //
string_view skipGiantCutsceneDesc   = "Skips the cutscene of the giants catching the moon";//
string_view skipPirateCutsceneDesc = "Skips the cutscene of the pirates attempting to enter\n"//
                                      "Great Bay Temple after hookshotting onto the turtle";//
/*------------------------------                                                           //
|        REGION OPTIONS        |                                                           //
------------------------------*/                                                           //
string_view NARegionDesc            = "                 North America\n"                   //
                                      "All three languages are supported,\n"               //
                                      "but Spanish Custom Text is incomplete,\n"           //
                                      "and ingame Spoiler Log is English only";            //
string_view EURegionDesc            = "                     Europe\n"                      //
                                      "Ingame Spoiler Log is English only\n\n"             //
                                      "Hints and Custom Text currently only support\n"     //
                                      "English, French, and Spanish\n\n"                   //
                                      "Expect inaccuracies in Spanish Custom Text, since\n"//
                                      "Latin Spanish (incomplete) is used instead";        //
string_view VersionDesc             = "Due to patch size when using version 1.1 it can \n" //
                                      "take up to 30 seconds to launch the game, this is\n"//
                                      "expected and will not effect gameplay";             //
string_view LanguageDesc            = "Selected region differs from console meaning a\n"   //
                                      "locale.txt file will need to be generated\n\n"      //
                                      "Please select your preferred language\n\n"          //
                                      "NOTE: Custom Text and Hints don't \n"               //
                                      "support German or Italian yet.\n"                   //
                                      "Also, Spanish is incomplete and will currently \n"  //
                                      "be Latin Spanish regardless of game region";        //
/*------------------------------                                                           //
| MOON AND MAJORA REQUIREMENTS |                                                           //
------------------------------*/                                                           //
string_view MoonRemainsRequiredDesc = "Select the number of Boss Remains needed to \n"     //
                                      "enter the moon by playing Oath to Order on the roof";//
string_view MajoraRemainsRequiredDesc="Select the number of Boss Remains needed to \n"     //
                                      "Fight Majora";                                      //
/*------------------------------                                                           //
|     STARTING INVENTORY      |                                                            //
------------------------------*/                                                           //
string_view startingSwordNoneDesc     = "Start with NO sword.\n"                           //
                                        "Starting with no sword will add 3\n"              //
                                        "progressive sword upgrades to the item pool.";    //
string_view startingSwordKokiriDesc   = "Start with the Kokiri Sword.\n"                   //
                                        "Starting with the Kokiri Sword will add 2 \n"     //
                                        "progressive sword upgrades to the item pool.";    //
string_view startingSwordRazorDesc    = "Start with the Razor Sword.\n"                    //
                                        "Starting with the Razor Sword will add 1 \n"      //
                                        "progressive sword upgrade to the item pool.";     //
string_view startingSwordGildedDesc   = "Start with the Gilded Sword.\n"                   //
                                        "Starting with the Gilded Sword will add 0 \n"     //
                                        "progressive sword upgrades to the item pool.";    //
string_view startingShieldNoneDesc    = "Start with NO shield.\n"                          //
                                        "Starting with no shield will add atleast 1 \n"    //
                                        "Hero Shield and 1 Mirror Shield to the item pool.";//
string_view startingShieldHerosDesc   = "Start with the Hero's Shield.\n"                  //
                                        "Starting with the Hero's Shield will add 1 \n"    //
                                        "Mirror Shield to the item pool.";                 //
string_view startingShieldMirrorDesc  = "Start with the Mirror Shield.\n"                    //
                                        "Starting with the Mirror Shield will not add any \n"//
                                        "additional shields to the item pool.";            //
/*------------------------------                                                           //
|       POSTMAN HAT            |                                                           //
------------------------------*/                                                           //
string_view showPostmanItemDesc      = "Visually shows the reward for the \n"              //
                                       "Postman's Freedom quest line \n"                   //
                                       "above the Postman's head.";                        //

/*------------------------------
|       IN-GAME OPTIONS        |
------------------------------*/
string_view ingameLTargetingDesc      = "Sets the L-Targeting mode on a new file.\n"       //
                                        "\"Vanilla\" is the game's default.";              //
string_view ingameFirstPersonCameraDesc = "Sets the first person camera's inversion on a\n"//
                                        "new file. \"Vanilla\" is the game's default.";    //
string_view ingameFreeCameraDesc      = "Sets the free camera's inversion on a new\n"      //
                                        "file. \"Vanilla\" is the game's default.";        //
string_view ingameMotionControlsDesc  = "Enables or disables motion controls on a new\n"   //
                                        "file. \"Vanilla\" is the game's default.";        //
string_view ingameSwimmingControlsDesc = "Sets the Zora swimming control scheme on a new\n"//
                                        "file. \"Vanilla\" is the game's default.";        //
string_view ingameAdjustVolumeDesc    = "Sets the overall volume on a new file.\n"         //
                                        "\"Vanilla\" is the game's default.";              //
string_view ingameMuteSoundDesc       = "Enables or Disables Sound Effects on a new file.";//
string_view ingameMuteBGMDesc         = "Enables or Disables Background Music on a new file.";//
string_view ingameFastSongsDesc       = "Allows for Adjusting length of playback of songs.\n"//
                                        "Don't Skip = Vanilla,\n"                          //
                                        "Skip allows for faster movement after playing song\n"//
                                        "With or without song audio playback.";            //
string_view ingameShuffleSFXDesc      = "Shuffle Sound Effects (Link's own sounds are\n"  //
                                        "left alone, see the two options below):\n"        //
                                        "Categorical = SFX are shuffled amongst similar\n"  //
                                        "sounds: cries, footsteps, doors, ...\n"           //
                                        "Chaos = All shuffled SFX in one pool.";            //
string_view ingameShuffleFootstepsDesc = "Shuffle Link's footsteps, jumps, landings and\n" //
                                        "moves such as the Deku spin among themselves\n"   //
                                        "when Shuffle Sound Effects is on. Can be changed\n"//
                                        "in the in-game menu.";                             //
string_view ingameShuffleLinkVoiceDesc = "Shuffle Link's voice among his own lines when\n" //
                                        "Shuffle Sound Effects is on. Each form keeps its\n"//
                                        "own voice. Can be changed in the in-game menu.";  //
string_view ingameCameraSpeedDesc     = "Sets the camera speed on a new file.\n"            //
                                        "0.25 = Slowest, 1.0 = Default, 5.0 = Fastest.";   //
/*------------------------------                                                           //
|        NOVICE TRICKS         |                                                           //
------------------------------*/                                                           //
string_view crossPoisonWaterDesc       = "Using a projectile kill the Octorok in Southern Swamp,\n"//
                                         "then cross the poison water while taking damage.\n"//
                                         "Minimum of 5 hearts is expected.";               //
string_view zoraJarsAsGoronDesc        = "Zora Jars minigame can be completed as Goron using a powder keg.";
/*------------------------------                                                           //
|     INTERMEDIATE TRICKS      |                                                           //
------------------------------*/                                                           //
string_view unloadPoisonOctorokDesc    = "Manipulate the large Octorok in Southern Swamp to unload it \n"
                                         "then cross the poison water by the Tourist Center.\n"  //
                                         "Minimum of 5 hearts is expected.";               //
/*------------------------------                                                           //
|        EXPERT GLITCHES       |                                                           //
------------------------------*/                                                           //
string_view goronMissileDesc           = "Perform the Goron Missile trick to reach areas faster or skip certain sections.";