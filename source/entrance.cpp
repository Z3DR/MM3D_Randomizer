#include "entrance.hpp"
#include "fill.hpp"
#include "settings.hpp"
#include "item_list.hpp"
#include "item_pool.hpp"
#include "item_location.hpp"
#include "debug.hpp"
#include "spoiler_log.hpp"

#include <unistd.h>

#include <vector>
#include <utility>
#include <set>
#include <map>

std::vector<rnd::EntranceOverride> entranceOverrides = {}; //entrance overrides list
std::array<u16, BLUE_WARP_OVERRIDES_COUNT> blueWarpOverrides = {}; //per boss blue warp destination, 0 for vanilla
bool noRandomEntrances = true;

typedef struct {
    EntranceType type;
    AreaKey parentRegion;
    AreaKey connectedRegion;
    u16 index;
    u16 blueWarp;
} EntranceLinkInfo;

using EntranceInfoPair = std::pair<EntranceLinkInfo, EntranceLinkInfo>;
using EntrancePair = std::pair<Entrance*, Entrance*>;

//The entrance randomization algorithm used here is a direct copy of
//the algorithm used in the original N64 randomizer (except now in C++ instead
//of python). It may be easier to understand the algorithm by looking at the
//base randomizer's code instead:
// https://github.com/TestRunnerSRL/OoT-Randomizer/blob/Dev/EntranceShuffle.py

void SetAllEntrancesData(std::vector<EntranceInfoPair>& entranceShuffleTable) {
  for (auto& entrancePair: entranceShuffleTable) {

    auto& forwardEntry = entrancePair.first;
    auto& returnEntry = entrancePair.second;

    //set data
    Entrance* forwardEntrance = AreaTable(forwardEntry.parentRegion)->GetExit(forwardEntry.connectedRegion);
    forwardEntrance->SetIndex(forwardEntry.index);
    forwardEntrance->SetBlueWarp(forwardEntry.blueWarp);
    forwardEntrance->SetType(forwardEntry.type);
    forwardEntrance->SetAsPrimary();
    // if type == 'Grotto':
    //     forward_entrance.data['index'] = 0x1000 + forward_entrance.data['grotto_id']
    if (returnEntry.parentRegion != NONE) {
      Entrance* returnEntrance = AreaTable(returnEntry.parentRegion)->GetExit(returnEntry.connectedRegion);
      returnEntrance->SetIndex(returnEntry.index);
      returnEntrance->SetBlueWarp(returnEntry.blueWarp);
      returnEntrance->SetType(returnEntry.type);
      forwardEntrance->BindTwoWay(returnEntrance);
      // if type == 'Grotto':
      //     return_entrance.data['index'] = 0x2000 + return_entrance.data['grotto_id']
    }
  }
}

static std::vector<Entrance*> AssumeEntrancePool(std::vector<Entrance*>& entrancePool) {
  std::vector<Entrance*> assumedPool = {};
  for (Entrance* entrance : entrancePool) {
    Entrance* assumedForward = entrance->AssumeReachable();
    if (entrance->GetReverse() != nullptr /*&& entrances are not decoupled*/) {
      Entrance* assumedReturn = entrance->GetReverse()->AssumeReachable();
      //mixed pool assumption stuff
      assumedForward->BindTwoWay(assumedReturn);
    }
    assumedPool.push_back(assumedForward);
  }
  return assumedPool;
}

//returns restrictive entrances and soft entrances in an array of size 2 (restrictive vector is index 0, soft is index 1)
static std::array<std::vector<Entrance*>, 2> SplitEntrancesByRequirements(std::vector<Entrance*>& entrancesToSplit, std::vector<Entrance*>& assumedEntrances) {
  //First, disconnect all root assumed entrances and save which regions they were originally connected to, so we can reconnect them later
  std::map<Entrance*, AreaKey> originalConnectedRegions = {};
  std::set<Entrance*> entrancesToDisconnect = {};
  for (Entrance* entrance : assumedEntrances) {
    entrancesToDisconnect.insert(entrance);
    if (entrance->GetReverse() != nullptr) {
      entrancesToDisconnect.insert(entrance->GetReverse());
    }
  }

  //disconnect each entrance temporarily to find restrictive vs soft entrances
  //soft entrances are ones that can be accessed by both ages (child/adult) at both times of day (day/night)
  //restrictive entrances are ones that do not meet this criteria
  for (Entrance* entrance : entrancesToDisconnect) {
    if (entrance->GetConnectedRegionKey() != NONE) {
      originalConnectedRegions[entrance] = entrance->Disconnect();
    }
  }

  std::vector<Entrance*> restrictiveEntrances = {};
  std::vector<Entrance*> softEntrances = {};

  Logic::LogicReset();
  // //Apply the effects of all advancement items to search for entrance accessibility
  std::vector<ItemKey> items = FilterFromPool(ItemPool, [](const ItemKey i){ return ItemTable(i).IsAdvancement();});
  for (ItemKey unplacedItem : items) {
    ItemTable(unplacedItem).ApplyEffect();
  }
  // run a search to see what's accessible
  GetAccessibleLocations(allLocations);

  for (Entrance* entrance : entrancesToSplit) {
    // if an entrance is accessible at all times it's a soft entrance with no restrictions
    if (entrance->ConditionsMet()) {
      softEntrances.push_back(entrance);
    } else {
      restrictiveEntrances.push_back(entrance);
    }
  }

  //Reconnect all disconnected entrances
  for (Entrance* entrance : entrancesToDisconnect) {
    entrance->Connect(originalConnectedRegions[entrance]);
  }

  return {restrictiveEntrances, softEntrances};
}

static bool AreEntrancesCompatible(Entrance* entrance, Entrance* target, std::vector<EntrancePair>& rollbacks) {

  //Entrances shouldn't connect to their own scene, fail in this situation
  if (entrance->GetParentRegion()->scene != "" && entrance->GetParentRegion()->scene == target->GetConnectedRegion()->scene) {
    auto message = "Entrance " + entrance->GetName() + " attempted to connect with own scene target " + target->to_string() + ". Connection failed.\n";
    PlacementLog_Msg(message);
    return false;
  }

  //one-way entrance stuff

  return true;
}

//Change connections between an entrance and a target assumed entrance, in order to test the connections afterwards if necessary
static void ChangeConnections(Entrance* entrance, Entrance* targetEntrance) {
  auto message = "Attempting to connect " + entrance->GetName() + " to " + targetEntrance->to_string() + "\n";
  PlacementLog_Msg(message);
  entrance->Connect(targetEntrance->Disconnect());
  entrance->SetReplacement(targetEntrance->GetReplacement());
  if (entrance->GetReverse() != nullptr /*&& entrances aren't decoupled*/) {
    targetEntrance->GetReplacement()->GetReverse()->Connect(entrance->GetReverse()->GetAssumed()->Disconnect());
    targetEntrance->GetReplacement()->GetReverse()->SetReplacement(entrance->GetReverse());
  }
}

static void RestoreConnections(Entrance* entrance, Entrance* targetEntrance) {
  targetEntrance->Connect(entrance->Disconnect());
  entrance->SetReplacement(nullptr);
  if (entrance->GetReverse() != nullptr /*&& entrances are not decoupled*/) {
    entrance->GetReverse()->GetAssumed()->Connect(targetEntrance->GetReplacement()->GetReverse()->Disconnect());
    targetEntrance->GetReplacement()->GetReverse()->SetReplacement(nullptr);
  }
}

static void DeleteTargetEntrance(Entrance* targetEntrance) {
  if (targetEntrance->GetConnectedRegionKey() != NONE) {
    targetEntrance->Disconnect();
  }
  if (targetEntrance->GetParentRegionKey() != NONE) {
    targetEntrance->GetParentRegion()->RemoveExit(targetEntrance);
    targetEntrance->SetParentRegion(NONE);
  }
}

static void ConfirmReplacement(Entrance* entrance, Entrance* targetEntrance) {
  DeleteTargetEntrance(targetEntrance);
  if (entrance->GetReverse() != nullptr /*&& entrances are not decoupled*/) {
    auto replacedReverse = targetEntrance->GetReplacement()->GetReverse();
    DeleteTargetEntrance(replacedReverse->GetReverse()->GetAssumed());
  }
}

struct BlueWarpLanding {
  AreaKey outside;
  AreaKey landing;
  u16 index;
};
static const std::array<BlueWarpLanding, 5> blueWarpLandings = {{
  {WOODFALL,                  WOODFALL,                      0x8610},
  {SNOWHEAD,                  SNOWHEAD,                      0xB210},
  {STONE_TOWER,               STONE_TOWER,                   0xAA20},
  {INVERTED_STONE_TOWER,      INVERTED_STONE_TOWER,          0xAC10},
  {ZORA_CAPE_TEMPLE_PLATFORM, ZORA_CAPE_TEMPLE_PLATFORM,     0x6A70},
}};

struct BlueWarpDungeon {
  AreaKey entrance;
  AreaKey outside;
  AreaKey bossRoom;
  AreaKey vanillaTarget;
};
static const std::array<BlueWarpDungeon, BLUE_WARP_OVERRIDES_COUNT> blueWarpDungeons = {{
  {WOODFALL_TEMPLE_ENTRANCE,    WOODFALL,                  WOODFALL_TEMPLE_BOSS_ROOM,    WOODFALL_TEMPLE_PRINCESS_ROOM},
  {SNOWHEAD_TEMPLE_ENTRANCE,    SNOWHEAD,                  SNOWHEAD_TEMPLE_BOSS_ROOM,    SNOWHEAD},
  //Twinmold is reached through the inverted temple, so its warp follows that door and not the upright one
  {STONE_TOWER_TEMPLE_INVERTED_ENTRANCE, INVERTED_STONE_TOWER, STONE_TOWER_TEMPLE_BOSS_ROOM, IKANA_CANYON},
  {GREAT_BAY_TEMPLE_ENTRANCE,   ZORA_CAPE_TEMPLE_PLATFORM, GREAT_BAY_TEMPLE_BOSS_ROOM,   ZORA_CAPE},
}};
static std::array<Entrance*, BLUE_WARP_OVERRIDES_COUNT> blueWarpExits = {};
static Entrance* princessRoomExit = nullptr;

static Entrance* GetDungeonExit(AreaKey dungeonEntrance) {
  for (Entrance& exit : AreaTable(dungeonEntrance)->exits) {
    if (exit.GetType() == EntranceType::Dungeon) {
      return &exit;
    }
  }
  return nullptr;
}

//Region outside the door that now leads to this dungeon, or NONE if its exit isn't placed yet
static AreaKey GetDungeonOutside(const BlueWarpDungeon& dungeon) {
  Entrance* dungeonExit = GetDungeonExit(dungeon.entrance);
  return dungeonExit == nullptr ? NONE : dungeonExit->GetConnectedRegionKey();
}

static const BlueWarpLanding* GetBlueWarpLanding(AreaKey outside) {
  for (const BlueWarpLanding& landing : blueWarpLandings) {
    if (landing.outside == outside) {
      return &landing;
    }
  }
  return nullptr;
}

static void FindBlueWarpExits() {
  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    blueWarpExits[i] = AreaTable(blueWarpDungeons[i].bossRoom)->GetExit(blueWarpDungeons[i].vanillaTarget);
  }
  princessRoomExit = AreaTable(WOODFALL_TEMPLE_PRINCESS_ROOM)->GetExit(WOODFALL);
}

static void SetBlueWarps() {
  const AreaKey woodfallTempleOutside = GetDungeonOutside(blueWarpDungeons[0]);
  princessRoomExit->Connect(woodfallTempleOutside == NONE ? WOODFALL : woodfallTempleOutside);

  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    const BlueWarpDungeon& dungeon = blueWarpDungeons[i];
    if (dungeon.bossRoom == WOODFALL_TEMPLE_BOSS_ROOM) {
      continue;
    }
    const AreaKey outside = GetDungeonOutside(dungeon);
    const BlueWarpLanding* landing = GetBlueWarpLanding(outside);
    if (outside == dungeon.outside || landing == nullptr) {
      blueWarpExits[i]->Connect(dungeon.vanillaTarget);
    } else {
      blueWarpExits[i]->Connect(landing->landing);
    }
  }
}

//Locations reachable in the vanilla world with every advancement item still in the pool.
//Not every location is reachable before the dungeon rewards and other fixed items are placed,
//so a shuffle is checked against this instead of against all locations.
static std::vector<LocationKey> reachableBeforeShuffle = {};

static void SearchWithAllAdvancementItems() {
  Logic::LogicReset();
  std::vector<ItemKey> itemsToPlace = FilterFromPool(ItemPool, [](const ItemKey i){ return ItemTable(i).IsAdvancement();});
  for (ItemKey unplacedItem : itemsToPlace) {
    ItemTable(unplacedItem).ApplyEffect();
  }
  GetAccessibleLocations(allLocations, SearchMode::AllLocationsReachable);
}

static void RecordReachableBeforeShuffle() {
  SearchWithAllAdvancementItems();
  reachableBeforeShuffle = FilterFromPool(allLocations, [](const LocationKey loc){ return Location(loc)->IsAddedToPool();});
}

static bool ValidateWorld(Entrance* entrancePlaced) {
  PlacementLog_Msg("Validating world\n");

  // Check that every location reachable before the shuffle still is
  SetBlueWarps();
  SearchWithAllAdvancementItems();
  for (LocationKey loc : reachableBeforeShuffle) {
    if (!Location(loc)->IsAddedToPool()) {
      PlacementLog_Msg("Location " + Location(loc)->GetName() + " no longer reachable\n");
      return false;
    }
  }

  //ensure both Impa's House entrances are in the same hint area because the cow is reachable from both sides

  /*check certain conditions when certain types of ER are enabled
  /EntranceType type = EntranceType::None;
  if (entrancePlaced != nullptr) {
    type = entrancePlaced->GetType();
  }*/
  /*if ((Settings::ShuffleOverworldEntrances */ /*|| specialInterior || spawnPositions*/ /*) && (entrancePlaced == nullptr*/ /*|| world.mix_entrance_pools != 'off'*/ //||
  /*type == EntranceType::SpecialInterior || type == EntranceType::Overworld || type == EntranceType::Spawn || type == EntranceType::WarpSong || type == EntranceType::OwlDrop)) {
    //At least one valid starting region with all basic refills should be reachable without using any items at the beginning of the seed
    Logic::LogicReset();
    GetAccessibleLocations({});
    if (!AreaTable(KOKIRI_FOREST)->HasAccess() && !AreaTable(KAKARIKO_VILLAGE)->HasAccess()) {
      PlacementLog_Msg("Invalid starting area\n");
      return false;
    }

    //Check that a region where time passes is always reachable as both ages without having collected any items
    Logic::LogicReset();
    GetAccessibleLocations({}, SearchMode::BothAgesNoItems);
    if (!Areas::HasTimePassAccess(AGE_CHILD) || !Areas::HasTimePassAccess(AGE_ADULT)) {
      PlacementLog_Msg("Time passing is not guaranteed as both ages\n");
      return false;
    }

    // The player should be able to get back to ToT after going through time, without having collected any items
    // This is important to ensure that the player never loses access to the pedestal after going through time
    if (Settings::ResolvedStartingAge == AGE_CHILD && !AreaTable(TEMPLE_OF_TIME)->Adult()) {
      PlacementLog_Msg("Path to Temple of Time as adult is not guaranteed\n");
      return false;
    } else if (Settings::ResolvedStartingAge == AGE_ADULT && !AreaTable(TEMPLE_OF_TIME)->Child()) {
      PlacementLog_Msg("Path to Temple of Time as child is not guaranteed\n");
      return false;
    }
  }

  // The Big Poe shop should always be accessible as adult without the need to use any bottles
  // This is important to ensure that players can never lock their only bottles by filling them with Big Poes they can't sell
  if ((Settings::ShuffleOverworldEntrances */ /*|| specialInterior*/ /*) && (entrancePlaced == nullptr */ /*|| world.mix_entrance_pools != 'off'*/ //||
  /*type == EntranceType::SpecialInterior || type == EntranceType::Overworld || type == EntranceType::Spawn || type == EntranceType::WarpSong || type == EntranceType::OwlDrop)) {
    Logic::LogicReset();
    GetAccessibleLocations({}, SearchMode::PoeCollectorAccess);
    if (!AreaTable(MARKET_GUARD_HOUSE)->Adult()) {
      PlacementLog_Msg("Big Poe Shop access is not guarenteed as adult\n");
      return false;
    }
  }*/

  return true;
}

static bool ReplaceEntrance(Entrance* entrance, Entrance* target, std::vector<EntrancePair>& rollbacks) {

  if (!AreEntrancesCompatible(entrance, target, rollbacks)) {
    return false;
  }
  ChangeConnections(entrance, target);
  if (ValidateWorld(entrance)) {
    rollbacks.push_back(EntrancePair{entrance, target});
    return true;
  } else {
    if (entrance->GetConnectedRegionKey() != NONE) {
      RestoreConnections(entrance, target);
    }
  }
  return false;
}

// Shuffle entrances by placing them instead of entrances in the provided target entrances list
static bool ShuffleEntrances(std::vector<Entrance*>& entrances, std::vector<Entrance*>& targetEntrances, std::vector<EntrancePair>& rollbacks) {

  //place all entrances in the pool, validating after every placement
  for (Entrance* entrance : entrances) {
    if (entrance->GetConnectedRegionKey() != NONE) {
      continue;
    }

    Shuffle(targetEntrances);
    for (Entrance* target : targetEntrances) {
      if (target->GetConnectedRegionKey() == NONE) {
        continue;
      }

      if (ReplaceEntrance(entrance, target, rollbacks)) {
        break;
      }
    }

    if (entrance->GetConnectedRegionKey() == NONE) {
      return false;
    }
  }

  //all entrances were validly connected
  return true;
}

static bool ShuffleEntrancePool(std::vector<Entrance*>& entrancePool, std::vector<Entrance*>& targetEntrances) {
  auto splitEntrances = SplitEntrancesByRequirements(entrancePool, targetEntrances);

  auto& restrictiveEntrances = splitEntrances[0];
  auto& softEntrances = splitEntrances[1];

  int retries = 20;
  while (retries > 0) {
    if (retries != 20) {
      auto message = "Failed to connect entrances. Retrying " + std::to_string(retries) + " more times.\n";
      PlacementLog_Msg(message);
    }
    retries--;

    std::vector<EntrancePair> rollbacks = {};

    //Shuffle Restrictive Entrances first while more regions are available in
    //order to heavily reduce the chances of the placement failing
    bool success = ShuffleEntrances(restrictiveEntrances, targetEntrances, rollbacks);
    if (success) {
      success = ShuffleEntrances(softEntrances, targetEntrances, rollbacks);
      if(!success) {
        for (auto& pair : rollbacks) {
          RestoreConnections(pair.first, pair.second);
        }
        continue;
      }
    } else {
      for (auto& pair : rollbacks) {
        RestoreConnections(pair.first, pair.second);
      }
      continue;
    }

    //fully validate the resulting world to ensure everything is still fine

    //If there are no issues, log the connections and continue
    for (auto& pair : rollbacks) {
      ConfirmReplacement(pair.first, pair.second);
    }
    return true;
  }

  printf("\x1b[29;0HEntrance Shuffle failed. Entrances will not be\nshuffled");
  return false;
}

//Process for setting up the shuffling of all entrances to be shuffled
void ShuffleAllEntrances() {
  noRandomEntrances = true;

  //Index: the entrance the game uses for this door (scene << 9 | spawn << 4). Values from
  //mm3d-practice-tools entrances.h.
  std::vector<EntranceInfoPair> entranceShuffleTable = {
                             //Parent Region                     Connected Region                  index
    {{EntranceType::Dungeon,   WOODFALL,                         WOODFALL_TEMPLE_ENTRANCE,         0x3000},
     {EntranceType::Dungeon,   WOODFALL_TEMPLE_ENTRANCE,         WOODFALL,                         0x8610}},
    {{EntranceType::Dungeon,   SNOWHEAD,                         SNOWHEAD_TEMPLE_ENTRANCE,         0x3C00},
     {EntranceType::Dungeon,   SNOWHEAD_TEMPLE_ENTRANCE,         SNOWHEAD,                         0xB210}},
    {{EntranceType::Dungeon,   ZORA_CAPE_TEMPLE_PLATFORM,        GREAT_BAY_TEMPLE_ENTRANCE,        0x8C00},
     {EntranceType::Dungeon,   GREAT_BAY_TEMPLE_ENTRANCE,        ZORA_CAPE_TEMPLE_PLATFORM,        0x6A70}},
    {{EntranceType::Dungeon,   STONE_TOWER,                      STONE_TOWER_TEMPLE_ENTRANCE,      0x2600},
     {EntranceType::Dungeon,   STONE_TOWER_TEMPLE_ENTRANCE,      STONE_TOWER,                      0xAA20}},
    {{EntranceType::Dungeon,   INVERTED_STONE_TOWER,             STONE_TOWER_TEMPLE_INVERTED_ENTRANCE, 0x2A00},
     {EntranceType::Dungeon,   STONE_TOWER_TEMPLE_INVERTED_ENTRANCE, INVERTED_STONE_TOWER,         0xAC10}},

    //Rooms with a single door
    {{EntranceType::Interior,  W_CLOCK_TOWN,                    CLOCK_TOWN_TRADING_POST,          0x6200},
     {EntranceType::Interior,  CLOCK_TOWN_TRADING_POST,         W_CLOCK_TOWN,                     0xD450}},
    {{EntranceType::Interior,  W_CLOCK_TOWN,                    CLOCK_TOWN_BOMB_SHOP,             0xCA00},
     {EntranceType::Interior,  CLOCK_TOWN_BOMB_SHOP,            W_CLOCK_TOWN,                     0xD460}},
    {{EntranceType::Interior,  W_CLOCK_TOWN,                    CLOCK_TOWN_POSTMAN_HOUSE,         0x5600},
     {EntranceType::Interior,  CLOCK_TOWN_POSTMAN_HOUSE,        W_CLOCK_TOWN,                     0xD470}},
    {{EntranceType::Interior,  W_CLOCK_TOWN,                    CLOCK_TOWN_LOTTERY,               0x6C00},
     {EntranceType::Interior,  CLOCK_TOWN_LOTTERY,              W_CLOCK_TOWN,                     0xD480}},
    {{EntranceType::Interior,  W_CLOCK_TOWN,                    CLOCK_TOWN_SWORDSMANS_SCHOOL,     0xA200},
     {EntranceType::Interior,  CLOCK_TOWN_SWORDSMANS_SCHOOL,    W_CLOCK_TOWN,                     0xD430}},
    {{EntranceType::Interior,  E_CLOCK_TOWN,                    CLOCK_TOWN_TREASURE_CHEST_GAME,   0x2800},
     {EntranceType::Interior,  CLOCK_TOWN_TREASURE_CHEST_GAME,  E_CLOCK_TOWN,                     0xD240}},
    {{EntranceType::Interior,  E_CLOCK_TOWN,                    CLOCK_TOWN_HONEY_DARLING,         0x0800},
     {EntranceType::Interior,  CLOCK_TOWN_HONEY_DARLING,        E_CLOCK_TOWN,                     0xD260}},
    {{EntranceType::Interior,  E_CLOCK_TOWN,                    CLOCK_TOWN_ARCHERY,               0x3A00},
     {EntranceType::Interior,  CLOCK_TOWN_ARCHERY,              E_CLOCK_TOWN,                     0xD280}},
    {{EntranceType::Interior,  E_CLOCK_TOWN,                    CLOCK_TOWN_MAYOR_HOUSE,           0x0000},
     {EntranceType::Interior,  CLOCK_TOWN_MAYOR_HOUSE,          E_CLOCK_TOWN,                     0xD270}},
    {{EntranceType::Interior,  E_CLOCK_TOWN,                    CLOCK_TOWN_BAR,                   0x2400},
     {EntranceType::Interior,  CLOCK_TOWN_BAR,                  E_CLOCK_TOWN,                     0xD2B0}},
    {{EntranceType::Interior,  N_CLOCK_TOWN,                    CLOCK_TOWN_FAIRY_FOUNTAIN,        0x4600},
     {EntranceType::Interior,  CLOCK_TOWN_FAIRY_FOUNTAIN,       N_CLOCK_TOWN,                     0xD630}},
    {{EntranceType::Interior,  N_CLOCK_TOWN,                    CLOCK_TOWN_DEKU_PLAYGROUND,       0x3600},
     {EntranceType::Interior,  CLOCK_TOWN_DEKU_PLAYGROUND,      N_CLOCK_TOWN,                     0xD640}},
    {{EntranceType::Interior,  ROAD_TO_SOUTHERN_SWAMP,          ROAD_TO_SOUTHERN_SWAMP_ARCHERY,   0x4200},
     {EntranceType::Interior,  ROAD_TO_SOUTHERN_SWAMP_ARCHERY,  ROAD_TO_SOUTHERN_SWAMP,           0x7A20}},
    {{EntranceType::Interior,  SOUTHERN_SWAMP_TERMINA_SIDE,     SWAMP_TOURIST_CENTER,             0xA800},
     {EntranceType::Interior,  SWAMP_TOURIST_CENTER,            SOUTHERN_SWAMP_TERMINA_SIDE,      0x8410}},
    {{EntranceType::Interior,  SOUTHERN_SWAMP_TERMINA_SIDE,     SOUTHERN_SWAMP_HAGS_POTION_SHOP,  0x0400},
     {EntranceType::Interior,  SOUTHERN_SWAMP_HAGS_POTION_SHOP, SOUTHERN_SWAMP_TERMINA_SIDE,      0x8450}},
    {{EntranceType::Interior,  WOODFALL,                        WOODFALL_FAIRY_FOUNTAIN,          0x4610},
     {EntranceType::Interior,  WOODFALL_FAIRY_FOUNTAIN,         WOODFALL,                         0x8620}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    ROMANI_RANCH_BARN,                0x0600},
     {EntranceType::Interior,  ROMANI_RANCH_BARN,               ROMANI_RANCH,                     0x6420}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    ROMANI_RANCH_HOUSE,               0x0610},
     {EntranceType::Interior,  ROMANI_RANCH_HOUSE,              ROMANI_RANCH,                     0x6430}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    CUCCO_SHACK,                      0x7E00},
     {EntranceType::Interior,  CUCCO_SHACK,                     ROMANI_RANCH,                     0x6440}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    DOGGY_RACETRACK,                  0x7C00},
     {EntranceType::Interior,  DOGGY_RACETRACK,                 ROMANI_RANCH,                     0x6450}},
    {{EntranceType::Interior,  MOUNTAIN_VILLAGE,                MOUNTAIN_SMITHY,                  0x5200},
     {EntranceType::Interior,  MOUNTAIN_SMITHY,                 MOUNTAIN_VILLAGE,                 0x9A10}},
    {{EntranceType::Interior,  MOUNTAIN_VILLAGE,                GORON_GRAVEYARD,                  0x9600},
     {EntranceType::Interior,  GORON_GRAVEYARD,                 MOUNTAIN_VILLAGE,                 0x9A30}},
    {{EntranceType::Interior,  GORON_VILLAGE_INTERIOR,          GORON_VILLAGE_SHOP,               0x7400},
     {EntranceType::Interior,  GORON_VILLAGE_SHOP,              GORON_VILLAGE_INTERIOR,           0x5E10}},
    {{EntranceType::Interior,  SNOWHEAD,                        SNOWHEAD_FAIRY_FOUNTAIN,          0x4620},
     {EntranceType::Interior,  SNOWHEAD_FAIRY_FOUNTAIN,         SNOWHEAD,                         0xB220}},
    {{EntranceType::Interior,  GREAT_BAY_COAST,                 FISHERMAN_HUT,                    0x7200},
     {EntranceType::Interior,  FISHERMAN_HUT,                   GREAT_BAY_COAST,                  0x6840}},
    {{EntranceType::Interior,  GREAT_BAY_COAST,                 GREAT_BAY_COAST_MARINE_LAB,       0x5800},
     {EntranceType::Interior,  GREAT_BAY_COAST_MARINE_LAB,      GREAT_BAY_COAST,                  0x6870}},
    {{EntranceType::Interior,  ZORA_CAPE,                       GREAT_BAY_FAIRY_FOUNTAIN,         0x4630},
     {EntranceType::Interior,  GREAT_BAY_FAIRY_FOUNTAIN,        ZORA_CAPE,                        0x6A50}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_TIJOS_ROOM,             0x9200},
     {EntranceType::Interior,  ZORA_HALL_TIJOS_ROOM,            ZORA_HALL,                        0x6060}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_JAPAS_ROOM,             0x9210},
     {EntranceType::Interior,  ZORA_HALL_JAPAS_ROOM,            ZORA_HALL,                        0x6050}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_LULUS_ROOM,             0x9220},
     {EntranceType::Interior,  ZORA_HALL_LULUS_ROOM,            ZORA_HALL,                        0x6030}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_EVANS_ROOM,             0x9230},
     {EntranceType::Interior,  ZORA_HALL_EVANS_ROOM,            ZORA_HALL,                        0x6040}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_SHOP,                   0x9250},
     {EntranceType::Interior,  ZORA_HALL_SHOP,                  ZORA_HALL,                        0x6020}},
    {{EntranceType::Interior,  IKANA_CANYON_UPPER,              IKANA_CANYON_POE_HUT,             0x9C00},
     {EntranceType::Interior,  IKANA_CANYON_POE_HUT,            IKANA_CANYON_UPPER,               0x2010}},
    {{EntranceType::Interior,  IKANA_CANYON_UPPER,              MUSIC_BOX_HOUSE,                  0xA400},
     {EntranceType::Interior,  MUSIC_BOX_HOUSE,                 IKANA_CANYON_UPPER,               0x2020}},
    {{EntranceType::Interior,  IKANA_CANYON_UPPER,              IKANA_CANYON_GREAT_FAIRY_FOUNTAIN,0x4640},
     {EntranceType::Interior,  IKANA_CANYON_GREAT_FAIRY_FOUNTAIN,IKANA_CANYON_UPPER,               0x20B0}},
    //The shop and the hideout share a scene, but only a peephole joins them
    {{EntranceType::Interior,        W_CLOCK_TOWN,                      CLOCK_TOWN_CURIOSITY_SHOP,         0x0E00},
     {EntranceType::Interior,        CLOCK_TOWN_CURIOSITY_SHOP,         W_CLOCK_TOWN,                      0xD440}},
    {{EntranceType::Interior,        LAUNDRY_POOL,                      LAUNDRY_POOL_KAFEI_HIDEOUT,        0x0E10},
     {EntranceType::Interior,        LAUNDRY_POOL_KAFEI_HIDEOUT,        LAUNDRY_POOL,                      0xDA10}},

    //Buildings with two doors, each door its own entrance: once shuffled, the building joins two places
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN,                      STOCKPOTINN,                       0xBC00},
     {EntranceType::SpecialInterior, STOCKPOTINN,                       E_CLOCK_TOWN,                      0xD290}},
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN_INN_BALCONY,          STOCKPOTINN_UPSTAIRS,              0xBC10},
     {EntranceType::SpecialInterior, STOCKPOTINN_UPSTAIRS,              E_CLOCK_TOWN_INN_BALCONY,          0xD2A0}},
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN,                      CLOCK_TOWN_BOMBERS_HIDEOUT,        0x4C00},
     {EntranceType::SpecialInterior, CLOCK_TOWN_BOMBERS_HIDEOUT,        E_CLOCK_TOWN,                      0xD220}},
    {{EntranceType::SpecialInterior, TERMINA_FIELD_OUTSIDE_OBSERVATORY, CLOCK_TOWN_OBSERVATORY,            0x4C10},
     {EntranceType::SpecialInterior, CLOCK_TOWN_OBSERVATORY,            TERMINA_FIELD_OUTSIDE_OBSERVATORY, 0x5490}},
  };

  SetAllEntrancesData(entranceShuffleTable);
  FindBlueWarpExits();
  RecordReachableBeforeShuffle();
  // one_way_entrance_pools = OrderedDict()
  std::map<EntranceType, std::vector<Entrance*>> entrancePools = {};
  // one_way_priorities = {}

  //owl drops

  //spawns

  //warpsongs

  //Shuffle Dungeon Entrances
  if (Settings::ShuffleDungeonEntrances) {
    entrancePools[EntranceType::Dungeon] = GetShuffleableEntrances(EntranceType::Dungeon);

    //If forest is closed don't allow a forest escape via spirit temple hands
    /*if (Settings::OpenForest.Is(OPENFOREST_CLOSED)) {
      FilterAndEraseFromPool(entrancePools[EntranceType::Dungeon], [](const Entrance* entrance){return entrance->GetParentRegionKey()    == KF_OUTSIDE_DEKU_TREE &&
                                                                                                       entrance->GetConnectedRegionKey() == DEKU_TREE_ENTRYWAY;});
    }*/

    //decoupled entrances stuff
  }

  //interior entrances
  if (Settings::ShuffleInteriorEntrances) {
    entrancePools[EntranceType::Interior] = GetShuffleableEntrances(EntranceType::Interior);
    if (Settings::ShuffleInteriorEntrances.Is((u8)InteriorEntrancesSetting::All)) {
      AddElementsToPool(entrancePools[EntranceType::Interior], GetShuffleableEntrances(EntranceType::SpecialInterior));
    }
  }

  //grotto entrances

  //overworld entrances
  /*if (Settings::ShuffleOverworldEntrances) {
    bool excludeOverworldReverse = false; //mix_entrance_pools == all && !decouple_entrances
    entrancePools[EntranceType::Overworld] = GetShuffleableEntrances(EntranceType::Overworld, excludeOverworldReverse);
    // if not worlds[0].decouple_entrances:
    //     entrance_pools['Overworld'].remove(world.get_entrance('GV Lower Stream -> Lake Hylia'))
  }*/

  //Set shuffled entrances as such
  for (auto& pool : entrancePools) {
    for (Entrance* entrance : pool.second) {
      entrance->SetAsShuffled();
      if (entrance->GetReverse() != nullptr) {
        entrance->GetReverse()->SetAsShuffled();
      }
    }
  }

  //combine entrance pools if mixing pools

  //Build target entrance pools and set the assumption for entrances being reachable
  //one way entrance stuff

  //assume entrance pools for each type
  std::map<EntranceType, std::vector<Entrance*>> targetEntrancePools = {};
  for (auto& pool : entrancePools) {
    targetEntrancePools[pool.first] = AssumeEntrancePool(pool.second);
  }

  //distribution stuff

  //check placed on-way entrances
  //remove replaced entrances so we don't place two in one target
  //remvoe priority targets if any placed entrances point at their regions

  //place priority entrances

  //delete all targets that we just placed from one way target pools so multiple one way entrances don't use the same target

  //shuffle all entrances among pools to shuffle
  for (auto& pool : entrancePools) {
    if (!ShuffleEntrancePool(pool.second, targetEntrancePools[pool.first])) {
      return; //noRandomEntrances is still set, so the caller puts every door back
    }
  }
  noRandomEntrances = false;
  SetBlueWarps();
}

//Other entrance indexes for the same door as a table index:
//Snowhead Temple and Stone Tower Temple without their intro, and Great Bay Temple from the
//Pirates' cutscene (the turtle ride ends there, or there directly with the cutscene skip).
static std::vector<u16> GetEntranceAliases(u16 index) {
  switch (index) {
    case 0x3C00: return {0x3C10};
    case 0x2600: return {0x2610};
    case 0x8C00: return {0x8C10};
    case 0x8610: return {0x8630}; //Woodfall from the Deku Princess's room
    case 0x8450: return {0x0C50}; //Thrown out of the potion shop once the swamp is clean
    default:     return {};
  }
}

//Create the set of entrances that will be overridden
void CreateEntranceOverrides() {
  entranceOverrides.clear();
  blueWarpOverrides = {};
  if (noRandomEntrances) {
    return;
  }
  PlacementLog_Msg("\nCREATING ENTRANCE OVERRIDES\n");
  auto allShuffleableEntrances = GetShuffleableEntrances(EntranceType::All, false);

  for (Entrance* entrance : allShuffleableEntrances) {

    //Double-check to make sure the entrance is actually shuffled
    if (!entrance->IsShuffled()) {
      continue;
    }

    auto message = "Setting " + entrance->to_string() + "\n";
    PlacementLog_Msg(message);

    u16 originalIndex = entrance->GetIndex();
    u16 replacementIndex = entrance->GetReplacement()->GetIndex();
    if (originalIndex == replacementIndex) {
      continue;
    }

    entranceOverrides.push_back({
      .index = originalIndex,
      .override = replacementIndex,
      .flags = 0,
      .reserved = 0,
    });
    //Other indexes the game uses for the same door lead to the same replacement
    for (u16 alias : GetEntranceAliases(originalIndex)) {
      entranceOverrides.push_back({
        .index = alias,
        .override = replacementIndex,
        .flags = 0,
        .reserved = 0,
      });
    }

    message = "\tOriginal: " + std::to_string(originalIndex) + "\n";
    PlacementLog_Msg(message);
    message = "\tReplacement " + std::to_string(replacementIndex) + "\n";
    PlacementLog_Msg(message);
  }

  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    const AreaKey outside = GetDungeonOutside(blueWarpDungeons[i]);
    const BlueWarpLanding* landing = GetBlueWarpLanding(outside);
    if (outside != blueWarpDungeons[i].outside && landing != nullptr) {
      blueWarpOverrides[i] = landing->index;
    }
  }
}

std::vector<Entrance*> GetBlueWarpExits() {
  return std::vector<Entrance*>(blueWarpExits.begin(), blueWarpExits.end());
}

Entrance* GetPrincessRoomExit() {
  return princessRoomExit;
}

std::vector<std::list<Entrance*>> playthroughEntrances;
