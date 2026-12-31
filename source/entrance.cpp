#include "entrance.hpp"
#include "fill.hpp"
#include "settings.hpp"
#include "item_list.hpp"
#include "item_pool.hpp"
#include "item_location.hpp"
#include "debug.hpp"
#include "spoiler_log.hpp"

#include <unistd.h>

#include <algorithm>
#include <vector>
#include <utility>
#include <set>
#include <map>

std::vector<rnd::EntranceOverride> entranceOverrides = {}; //entrance overrides list
std::vector<rnd::GrottoOverride> grottoOverrides = {}; //grotto holes with a new destination
std::array<rnd::GrottoDestination, GROTTOS_COUNT> grottoDestinations = {}; //in the order of the grottos table
std::array<rnd::GrottoReturn, GROTTOS_COUNT> grottoReturns = {}; //in the order of the grottos table
rnd::EntranceTracker entranceTracker = {}; //in-game list of shuffled doors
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
    if (returnEntry.parentRegion != NONE) {
      Entrance* returnEntrance = AreaTable(returnEntry.parentRegion)->GetExit(returnEntry.connectedRegion);
      returnEntrance->SetIndex(returnEntry.index);
      returnEntrance->SetBlueWarp(returnEntry.blueWarp);
      returnEntrance->SetType(returnEntry.type);
      forwardEntrance->BindTwoWay(returnEntrance);
    }
  }
}

static u16 GetBeanGrottoExit(AreaKey region);

//Unplaced exits of these rooms don't count as access to the area outside
static bool IsDeadEnd(const Entrance* entrance) {
  switch (entrance->GetType()) {
    case EntranceType::Dungeon:
    case EntranceType::Interior:
    case EntranceType::Shop:
    case EntranceType::FairyFountain:
    case EntranceType::MoonTrial:
      return true;
    case EntranceType::Grotto:
      return GetBeanGrottoExit(entrance->GetConnectedRegionKey()) == 0;
    case EntranceType::SpecialArea:
      //A passage connects the well and the castle
      return entrance->GetConnectedRegionKey() != BENEATH_THE_WELL_ENTRANCE && entrance->GetConnectedRegionKey() != IKANA_CASTLE_SHORTCUT;
    default:
      return false;
  }
}

static std::vector<Entrance*> AssumeEntrancePool(std::vector<Entrance*>& entrancePool) {
  std::vector<Entrance*> assumedPool = {};
  for (Entrance* entrance : entrancePool) {
    const bool isDeadEnd = IsDeadEnd(entrance);
    Entrance* assumedForward = entrance->AssumeReachable();
    if (entrance->GetReverse() != nullptr /*&& entrances are not decoupled*/) {
      Entrance* assumedReturn = entrance->GetReverse()->AssumeReachable();
      if (isDeadEnd) {
        assumedReturn->SetCondition([]{return false;});
      }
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


struct Grotto {
  AreaKey outside;
  AreaKey region;
  u16 entrance;
  u8 data;
  //Where the player lands when leaving through this hole
  u16 returnEntrance;
  u8 room;
  s16 pos[3];
  s16 degrees;
};
static const std::vector<Grotto> grottos = {
  {TERMINA_FIELD,                TERMINA_FIELD_PEAHAT_GROTTO,               0x14D0, 0x1F, 0x5400, 0, {-2317, -219, 3418}, 119},
  {TERMINA_FIELD,                TERMINA_FIELD_DODONGO_GROTTO,              0x1470, 0x1F, 0x5400, 0, {-2385, -279, -3326}, 58},
  {TERMINA_FIELD,                TERMINA_FIELD_BIO_BABA_GROTTO,             0x14B0, 0x1F, 0x5400, 0, {-5159, -279, -571}, 0},
  {TERMINA_FIELD,                TERMINA_FIELD_PILLAR_GROTTO,               0x1440, 0x9A, 0x5400, 0, {2367, 319, -192}, 0},
  {TERMINA_FIELD,                TERMINA_FIELD_GRASS_GROTTO,                0x1440, 0x3F, 0x5400, 0, {1012, -219, 3642}, 239},
  {TERMINA_FIELD,                TERMINA_FIELD_BUSINESS_SCRUB_GROTTO,       0x1490, 0x1F, 0x5400, 0, {3223, 219, 1417}, 253},
  {TERMINA_FIELD,                TERMINA_FIELD_COW_GROTTO,                  0x14A0, 0x1F, 0x5400, 0, {-375, -220, 3976}, 180},
  {TERMINA_FIELD,                TERMINA_FIELD_GOSSIP_STONES_WEST_GROTTO,   0x1400, 0x1F, 0x5400, 0, {-2782, 50, -1654}, 329},
  {TERMINA_FIELD,                TERMINA_FIELD_GOSSIP_STONES_SOUTH_GROTTO,  0x1410, 0x1F, 0x5400, 0, {-1592, -219, 4622}, 244},
  {TERMINA_FIELD,                TERMINA_FIELD_GOSSIP_STONES_EAST_GROTTO,   0x1420, 0x1F, 0x5400, 0, {4450, 256, 925}, 211},
  {TERMINA_FIELD,                TERMINA_FIELD_GOSSIP_STONES_NORTH_GROTTO,  0x1430, 0x1F, 0x5400, 0, {192, 50, -3138}, 298},
  {ROAD_TO_SOUTHERN_SWAMP,       ROAD_TO_SWAMP_GROTTO,                      0x1440, 0x3E, 0x7A00, 0, {104, -182, 2202}, 23},
  {SOUTHERN_SWAMP_PALACE_SIDE,   SOUTHERN_SWAMP_NEAR_SPIDER_HOUSE_GROTTO,   0x1440, 0x3D, 0x8400, 1, {-1700, 38, 1800}, 330},
  {MYSTERY_WOODS,                SOUTHERN_SWAMP_MYSTERY_WOODS_GROTTO,       0x1440, 0x5C, 0xC200, 2, {2, 0, -889}, 0},
  {DEKU_PALACE,                  DEKU_PALACE_BEAN_GROTTO,                   0x14C0, 0x00, 0x5000, 1, {1205, 0, 1016}, 0},
  {DEKU_PALACE,                  DEKU_PALACE_OUTER_BEAN_GROTTO,             0x1460, 0x00, 0x5000, 0, {1818, 0, 700}, 0},
  {MOUNTAIN_VILLAGE,             MOUNTAIN_VILLAGE_SPRING_WATER_GROTTO,      0x1440, 0x3B, 0xAE00, 1, {2406, 1168, -1197}, 303},
  {TWIN_ISLANDS,                 TWIN_ISLANDS_SPRING_WATER_GROTTO,          0x1450, 0xFF, 0xB400, 0, {589, 197, 53}, 240},
  {GORON_RACETRACK,              TWIN_ISLANDS_GORON_RACETRACK_GROTTO,       0x1440, 0x99, 0xB400, 0, {-1309, 320, 142}, 68},
  {ROAD_TO_SNOWHEAD_UPPER,       ROAD_TO_SNOWHEAD_GROTTO,                   0x1440, 0x33, 0xB000, 0, {-987, 360, -2339}, 253},
  {GREAT_BAY_COAST,              GREAT_BAY_COAST_GROTTO,                    0x1440, 0x37, 0x6800, 0, {1316, 82, 5036}, 298},
  {GREAT_BAY_COAST,              GREAT_BAY_COAST_COW_GROTTO,                0x14A0, 0xFF, 0x6800, 0, {2077, 333, -215}, 285},
  {ZORA_CAPE,                    ZORA_CAPE_GROTTO,                          0x1440, 0x95, 0x6A00, 0, {-562, 81, 2707}, 283},
  {ROAD_TO_IKANA,                ROAD_TO_IKANA_GROTTO,                      0x1440, 0x96, 0xA000, 0, {-428, 200, -335}, 253},
  {IKANA_GRAVEYARD,              IKANA_GRAVEYARD_GROTTO,                    0x1440, 0xB8, 0x8000, 1, {106, 316, -1777}, 205},
  {IKANA_CANYON,                 IKANA_CANYON_SECRET_SHRINE_GROTTO,         0x1440, 0xB4, 0x2000, 2, {-2475, -505, 2475}, 230},
};
//Several grottos share an entrance, so each gets its own GROTTO_INDEX and GROTTO_RETURN_INDEX value

//The two ends of the bean grotto and the exit each one uses
static u16 GetBeanGrottoExit(AreaKey region) {
  switch (region) {
    case DEKU_PALACE_BEAN_GROTTO:       return 0x5090;
    case DEKU_PALACE_OUTER_BEAN_GROTTO: return 0x5080;
    default:                            return 0;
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
  AreaKey bossDoor; //Region with the temple's boss door
  const char* boss;
};
static const std::array<BlueWarpDungeon, BLUE_WARP_OVERRIDES_COUNT> blueWarpDungeons = {{
  {WOODFALL_TEMPLE_ENTRANCE,    WOODFALL,                  WOODFALL_TEMPLE_BOSS_ROOM,    WOODFALL_TEMPLE_PRINCESS_ROOM, WOODFALL_TEMPLE_PRE_BOSS_ROOM,    "Odolwa"},
  {SNOWHEAD_TEMPLE_ENTRANCE,    SNOWHEAD,                  SNOWHEAD_TEMPLE_BOSS_ROOM,    SNOWHEAD,                      SNOWHEAD_TEMPLE_MAIN_ROOM_4F,     "Goht"},
  //Twinmold is reached through the inverted temple, so its warp follows that door and not the upright one
  {STONE_TOWER_TEMPLE_INVERTED_ENTRANCE, INVERTED_STONE_TOWER, STONE_TOWER_TEMPLE_BOSS_ROOM, IKANA_CANYON,                  STONE_TOWER_TEMPLE_PRE_BOSS_ROOM, "Twinmold"},
  {GREAT_BAY_TEMPLE_ENTRANCE,   ZORA_CAPE_TEMPLE_PLATFORM, GREAT_BAY_TEMPLE_BOSS_ROOM,   ZORA_CAPE,                     GREAT_BAY_TEMPLE_PRE_BOSS_ROOM,   "Gyorg"},
}};
static std::array<Entrance*, BLUE_WARP_OVERRIDES_COUNT> blueWarpExits = {};
static std::array<Entrance*, BLUE_WARP_OVERRIDES_COUNT> bossDoors = {};
static Entrance* princessRoomExit = nullptr;

static Entrance* GetDungeonExit(AreaKey dungeonEntrance) {
  for (Entrance& exit : AreaTable(dungeonEntrance)->exits) {
    if (exit.GetType() == EntranceType::Dungeon) {
      return &exit;
    }
  }
  return nullptr;
}

//Temple whose boss door leads to this boss room, or nullptr if the boss isn't placed yet
static const BlueWarpDungeon* GetBossTemple(AreaKey bossRoom) {
  for (size_t i = 0; i < bossDoors.size(); i++) {
    if (bossDoors[i]->GetConnectedRegionKey() == bossRoom) {
      return &blueWarpDungeons[i];
    }
  }
  return nullptr;
}

static AreaKey GetBossOutside(const BlueWarpDungeon& dungeon) {
  const BlueWarpDungeon* temple = GetBossTemple(dungeon.bossRoom);
  Entrance* dungeonExit = temple == nullptr ? nullptr : GetDungeonExit(temple->entrance);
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

//The entrance a boss's blue warp uses when its temple is at this location
static u16 GetBlueWarpIndex(const BlueWarpDungeon& dungeon, AreaKey outside) {
  const BlueWarpLanding* landing = GetBlueWarpLanding(outside);
  return landing != nullptr ? landing->index : GetDungeonExit(GetBossTemple(dungeon.bossRoom)->entrance)->GetReplacement()->GetIndex();
}

static void FindBlueWarpExits() {
  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    blueWarpExits[i] = AreaTable(blueWarpDungeons[i].bossRoom)->GetExit(blueWarpDungeons[i].vanillaTarget);
    bossDoors[i] = AreaTable(blueWarpDungeons[i].bossDoor)->GetExit(blueWarpDungeons[i].bossRoom);
  }
  princessRoomExit = AreaTable(WOODFALL_TEMPLE_PRINCESS_ROOM)->GetExit(WOODFALL);
}

static void SetBlueWarps() {
  const AreaKey odolwaOutside = GetBossOutside(blueWarpDungeons[0]);
  princessRoomExit->Connect(odolwaOutside == NONE ? WOODFALL : odolwaOutside);

  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    const BlueWarpDungeon& dungeon = blueWarpDungeons[i];
    if (dungeon.bossRoom == WOODFALL_TEMPLE_BOSS_ROOM) {
      continue;
    }
    const AreaKey outside = GetBossOutside(dungeon);
    const BlueWarpLanding* landing = GetBlueWarpLanding(outside);
    if (outside == dungeon.outside || outside == NONE) {
      blueWarpExits[i]->Connect(dungeon.vanillaTarget);
    } else {
      blueWarpExits[i]->Connect(landing != nullptr ? landing->landing : outside);
    }
  }
}

//Locations reachable in the vanilla world with every advancement item still in the pool.
//Not every location is reachable before the dungeon rewards and other fixed items are placed,
//so a shuffle is checked against this instead of against all locations.
static std::vector<LocationKey> reachableBeforeShuffle = {};

static void SearchWithAllAdvancementItems() {
  Logic::LogicReset();
  //Vanilla remains must be collected from the bosses, because the Moon trials need them
  const bool hasVanillaRewards = Settings::Logic.Is(LogicSetting::LOGIC_VANILLA) ||
                                 Settings::ShuffleRewards.Is((u8)RewardShuffleSetting::REWARDSHUFFLE_END_OF_DUNGEON);
  std::vector<ItemKey> itemsToPlace = FilterFromPool(ItemPool, [&](const ItemKey i){
    return ItemTable(i).IsAdvancement() && !(hasVanillaRewards && ItemTable(i).GetItemType() == ITEMTYPE_DUNGEONREWARD);
  });
  for (ItemKey unplacedItem : itemsToPlace) {
    ItemTable(unplacedItem).ApplyEffect();
  }
  if (hasVanillaRewards) {
    for (LocationKey loc : dungeonRewardLocations) {
      Location(loc)->PlaceVanillaItem();
    }
  }
  GetAccessibleLocations(allLocations, SearchMode::AllLocationsReachable);
  if (hasVanillaRewards) {
    for (LocationKey loc : dungeonRewardLocations) {
      Location(loc)->SetPlacedItem(NONE);
    }
  }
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
  //Place the Moon trial doors first. Few areas can go behind them, because the Moon can need all four remains.
  for (auto entrances : {&softEntrances, &restrictiveEntrances}) {
    auto trials = FilterAndEraseFromPool(*entrances, [](const Entrance* entrance){return entrance->GetType() == EntranceType::MoonTrial;});
    restrictiveEntrances.insert(restrictiveEntrances.begin(), trials.begin(), trials.end());
  }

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
    {{EntranceType::Interior,  N_CLOCK_TOWN,                    CLOCK_TOWN_DEKU_PLAYGROUND,       0x3600},
     {EntranceType::Interior,  CLOCK_TOWN_DEKU_PLAYGROUND,      N_CLOCK_TOWN,                     0xD640}},
    {{EntranceType::Interior,  ROAD_TO_SOUTHERN_SWAMP,          ROAD_TO_SOUTHERN_SWAMP_ARCHERY,   0x4200},
     {EntranceType::Interior,  ROAD_TO_SOUTHERN_SWAMP_ARCHERY,  ROAD_TO_SOUTHERN_SWAMP,           0x7A20}},
    {{EntranceType::Interior,  SOUTHERN_SWAMP_TERMINA_SIDE,     SWAMP_TOURIST_CENTER,             0xA800},
     {EntranceType::Interior,  SWAMP_TOURIST_CENTER,            SOUTHERN_SWAMP_TERMINA_SIDE,      0x8410}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    ROMANI_RANCH_BARN,                0x0600},
     {EntranceType::Interior,  ROMANI_RANCH_BARN,               ROMANI_RANCH,                     0x6420}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    ROMANI_RANCH_HOUSE,               0x0610},
     {EntranceType::Interior,  ROMANI_RANCH_HOUSE,              ROMANI_RANCH,                     0x6430}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    CUCCO_SHACK,                      0x7E00},
     {EntranceType::Interior,  CUCCO_SHACK,                     ROMANI_RANCH,                     0x6440}},
    {{EntranceType::Interior,  ROMANI_RANCH,                    DOGGY_RACETRACK,                  0x7C00},
     {EntranceType::Interior,  DOGGY_RACETRACK,                 ROMANI_RANCH,                     0x6450}},
    {{EntranceType::Interior,  GORON_VILLAGE,                   GORON_VILLAGE_INTERIOR,           0x5E00},
     {EntranceType::Interior,  GORON_VILLAGE_INTERIOR,          GORON_VILLAGE,                    0x9420}},
    {{EntranceType::Interior,  DEKU_PALACE,                     DEKU_PALACE_INTERIOR_THRONE_ROOM, 0x7600},
     {EntranceType::Interior,  DEKU_PALACE_INTERIOR_THRONE_ROOM,DEKU_PALACE,                      0x5020}},
    {{EntranceType::Interior,  DEKU_PALACE,                     DEKU_PALACE_INTERIOR_SIDE_ROOM,   0x7610},
     {EntranceType::Interior,  DEKU_PALACE_INTERIOR_SIDE_ROOM,  DEKU_PALACE,                      0x5030}},
    {{EntranceType::Interior,  MOUNTAIN_VILLAGE,                MOUNTAIN_SMITHY,                  0x5200},
     {EntranceType::Interior,  MOUNTAIN_SMITHY,                 MOUNTAIN_VILLAGE,                 0x9A10}},
    {{EntranceType::Interior,  MOUNTAIN_VILLAGE,                GORON_GRAVEYARD,                  0x9600},
     {EntranceType::Interior,  GORON_GRAVEYARD,                 MOUNTAIN_VILLAGE,                 0x9A30}},
    {{EntranceType::Interior,  GREAT_BAY_COAST,                 FISHERMAN_HUT,                    0x7200},
     {EntranceType::Interior,  FISHERMAN_HUT,                   GREAT_BAY_COAST,                  0x6840}},
    {{EntranceType::Interior,  GREAT_BAY_COAST,                 GREAT_BAY_COAST_MARINE_LAB,       0x5800},
     {EntranceType::Interior,  GREAT_BAY_COAST_MARINE_LAB,      GREAT_BAY_COAST,                  0x6870}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_TIJOS_ROOM,             0x9200},
     {EntranceType::Interior,  ZORA_HALL_TIJOS_ROOM,            ZORA_HALL,                        0x6060}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_JAPAS_ROOM,             0x9210},
     {EntranceType::Interior,  ZORA_HALL_JAPAS_ROOM,            ZORA_HALL,                        0x6050}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_LULUS_ROOM,             0x9220},
     {EntranceType::Interior,  ZORA_HALL_LULUS_ROOM,            ZORA_HALL,                        0x6030}},
    {{EntranceType::Interior,  ZORA_HALL,                       ZORA_HALL_EVANS_ROOM,             0x9230},
     {EntranceType::Interior,  ZORA_HALL_EVANS_ROOM,            ZORA_HALL,                        0x6040}},
    {{EntranceType::Interior,  IKANA_CANYON_UPPER,              IKANA_CANYON_POE_HUT,             0x9C00},
     {EntranceType::Interior,  IKANA_CANYON_POE_HUT,            IKANA_CANYON_UPPER,               0x2010}},
    {{EntranceType::Interior,  IKANA_CANYON_UPPER,              MUSIC_BOX_HOUSE,                  0xA400},
     {EntranceType::Interior,  MUSIC_BOX_HOUSE,                 IKANA_CANYON_UPPER,               0x2020}},
    {{EntranceType::Interior,        LAUNDRY_POOL,                      LAUNDRY_POOL_KAFEI_HIDEOUT,        0x0E10},
     {EntranceType::Interior,        LAUNDRY_POOL_KAFEI_HIDEOUT,        LAUNDRY_POOL,                      0xDA10}},

    //Shops. The curiosity shop shares a scene with the hideout above, but only a peephole joins them
    {{EntranceType::Shop,          W_CLOCK_TOWN,                     CLOCK_TOWN_TRADING_POST,           0x6200},
     {EntranceType::Shop,          CLOCK_TOWN_TRADING_POST,          W_CLOCK_TOWN,                      0xD450}},
    {{EntranceType::Shop,          W_CLOCK_TOWN,                     CLOCK_TOWN_BOMB_SHOP,              0xCA00},
     {EntranceType::Shop,          CLOCK_TOWN_BOMB_SHOP,             W_CLOCK_TOWN,                      0xD460}},
    {{EntranceType::Shop,          SOUTHERN_SWAMP_TERMINA_SIDE,      SOUTHERN_SWAMP_HAGS_POTION_SHOP,   0x0400},
     {EntranceType::Shop,          SOUTHERN_SWAMP_HAGS_POTION_SHOP,  SOUTHERN_SWAMP_TERMINA_SIDE,       0x8450}},
    {{EntranceType::Shop,          GORON_VILLAGE_INTERIOR,           GORON_VILLAGE_SHOP,                0x7400},
     {EntranceType::Shop,          GORON_VILLAGE_SHOP,               GORON_VILLAGE_INTERIOR,            0x5E10}},
    {{EntranceType::Shop,          ZORA_HALL,                        ZORA_HALL_SHOP,                    0x9250},
     {EntranceType::Shop,          ZORA_HALL_SHOP,                   ZORA_HALL,                         0x6020}},
    {{EntranceType::Shop,          W_CLOCK_TOWN,                     CLOCK_TOWN_CURIOSITY_SHOP,         0x0E00},
     {EntranceType::Shop,          CLOCK_TOWN_CURIOSITY_SHOP,        W_CLOCK_TOWN,                      0xD440}},

    //Great Fairy fountains
    {{EntranceType::FairyFountain, N_CLOCK_TOWN,                     CLOCK_TOWN_FAIRY_FOUNTAIN,         0x4600},
     {EntranceType::FairyFountain, CLOCK_TOWN_FAIRY_FOUNTAIN,        N_CLOCK_TOWN,                      0xD630}},
    {{EntranceType::FairyFountain, WOODFALL_FOUNTAIN_PLATFORM,       WOODFALL_FAIRY_FOUNTAIN,           0x4610},
     {EntranceType::FairyFountain, WOODFALL_FAIRY_FOUNTAIN,          WOODFALL_FOUNTAIN_PLATFORM,        0x8620}},
    {{EntranceType::FairyFountain, SNOWHEAD,                         SNOWHEAD_FAIRY_FOUNTAIN,           0x4620},
     {EntranceType::FairyFountain, SNOWHEAD_FAIRY_FOUNTAIN,          SNOWHEAD,                          0xB220}},
    {{EntranceType::FairyFountain, ZORA_CAPE,                        GREAT_BAY_FAIRY_FOUNTAIN,          0x4630},
     {EntranceType::FairyFountain, GREAT_BAY_FAIRY_FOUNTAIN,         ZORA_CAPE,                         0x6A50}},
    {{EntranceType::FairyFountain, IKANA_CANYON_UPPER,               IKANA_CANYON_GREAT_FAIRY_FOUNTAIN, 0x4640},
     {EntranceType::FairyFountain, IKANA_CANYON_GREAT_FAIRY_FOUNTAIN,IKANA_CANYON_UPPER,                0x20B0}},

    {{EntranceType::ClockTower,    S_CLOCK_TOWN,                     CLOCK_TOWER,                       0xC010},
     {EntranceType::ClockTower,    CLOCK_TOWER,                      S_CLOCK_TOWN,                      0xD800}},

    //Special areas
    {{EntranceType::SpecialArea, SOUTHERN_SWAMP_PALACE_SIDE,      SSH_ENTRANCE,                      0x4800},
     {EntranceType::SpecialArea, SSH_ENTRANCE,                    SOUTHERN_SWAMP_PALACE_SIDE,        0x8480}},
    {{EntranceType::SpecialArea, GORON_VILLAGE,                   GORON_VILLAGE_LENS_CAVE,           0x1500},
     {EntranceType::SpecialArea, GORON_VILLAGE_LENS_CAVE,         GORON_VILLAGE,                     0x9430}},
    {{EntranceType::SpecialArea, GREAT_BAY_COAST_FORTRESS,        PIRATE_FORTRESS_EXTERIOR,          0x7000},
     {EntranceType::SpecialArea, PIRATE_FORTRESS_EXTERIOR,        GREAT_BAY_COAST_FORTRESS,          0x6850}},
    //The underwater gate. The sewers' other door still leads to the fortress.
    {{EntranceType::SpecialArea, PIRATE_FORTRESS_EXTERIOR,        PIRATE_FORTRESS_MAZE_ROOM,         0x4090},
     {EntranceType::SpecialArea, PIRATE_FORTRESS_MAZE_ROOM,       PIRATE_FORTRESS_EXTERIOR,          0x7020}},
    {{EntranceType::SpecialArea, GREAT_BAY_COAST,                 OSH_ENTRANCE,                      0x4A00},
     {EntranceType::SpecialArea, OSH_ENTRANCE,                    GREAT_BAY_COAST,                   0x6880}},
    {{EntranceType::SpecialArea, IKANA_CANYON,                    SECRET_SHRINE_ENTRANCE,            0xBA00},
     {EntranceType::SpecialArea, SECRET_SHRINE_ENTRANCE,          IKANA_CANYON,                      0x20C0}},
    {{EntranceType::SpecialArea, IKANA_CANYON_UPPER,              BENEATH_THE_WELL_ENTRANCE,         0x9000},
     {EntranceType::SpecialArea, BENEATH_THE_WELL_ENTRANCE,       IKANA_CANYON_UPPER,                0x2050}},
    {{EntranceType::SpecialArea, IKANA_CANYON_UPPER,              IKANA_CASTLE_SHORTCUT,             0x3410},
     {EntranceType::SpecialArea, IKANA_CASTLE_SHORTCUT,           IKANA_CANYON_UPPER,                0x2080}},
    {{EntranceType::SpecialArea, DEKU_PALACE_SHRINE_DOOR,         DEKU_SHRINE,                       0x9E00},
     {EntranceType::SpecialArea, DEKU_SHRINE,                     DEKU_PALACE_SHRINE_DOOR,           0x5040}},
    {{EntranceType::SpecialArea, TWIN_ISLANDS,                    GORON_RACETRACK,                   0xD000},
     {EntranceType::SpecialArea, GORON_RACETRACK,                 TWIN_ISLANDS,                      0xB420}},
    {{EntranceType::SpecialArea, GREAT_BAY_COAST,                 PINNACLE_ROCK,                     0x4400},
     {EntranceType::SpecialArea, PINNACLE_ROCK,                   GREAT_BAY_COAST,                   0x6830}},
    {{EntranceType::SpecialArea, ZORA_CAPE,                       WATERFALL_RAPIDS,                  0x8E00},
     {EntranceType::SpecialArea, WATERFALL_RAPIDS,                ZORA_CAPE,                         0x6A40}},
    {{EntranceType::SpecialArea, IKANA_CANYON_UPPER,              IKANA_CANYON_CAVE,                 0x20E0},
     {EntranceType::SpecialArea, IKANA_CANYON_CAVE,               IKANA_CANYON_UPPER,                0x20D0}},
    {{EntranceType::SpecialArea, IKANA_GRAVEYARD,                 IKANA_GRAVEYARD_BELOW_GRAVE1,      0x0A10},
     {EntranceType::SpecialArea, IKANA_GRAVEYARD_BELOW_GRAVE1,    IKANA_GRAVEYARD,                   0x8030}},
    {{EntranceType::SpecialArea, IKANA_GRAVEYARD,                 IKANA_GRAVEYARD_BELOW_GRAVE2,      0x0A00},
     {EntranceType::SpecialArea, IKANA_GRAVEYARD_BELOW_GRAVE2,    IKANA_GRAVEYARD,                   0x8020}},
    {{EntranceType::SpecialArea, IKANA_GRAVEYARD,                 IKANA_GRAVEYARD_BELOW_GRAVE3,      0x5A00},
     {EntranceType::SpecialArea, IKANA_GRAVEYARD_BELOW_GRAVE3,    IKANA_GRAVEYARD,                   0x8010}},

    //Patch checks the scene to tell them apart
    {{EntranceType::MoonTrial, THE_MOON_TREE_ROOM,              THE_MOON_DEKU_TRIAL,               0x4E00},
     {EntranceType::MoonTrial, THE_MOON_DEKU_TRIAL,             THE_MOON_TREE_ROOM,                TRIAL_EXIT_INDEX + 0x00}},
    {{EntranceType::MoonTrial, THE_MOON_TREE_ROOM,              THE_MOON_GORON_TRIAL,              0x7800},
     {EntranceType::MoonTrial, THE_MOON_GORON_TRIAL,            THE_MOON_TREE_ROOM,                TRIAL_EXIT_INDEX + 0x10}},
    {{EntranceType::MoonTrial, THE_MOON_TREE_ROOM,              THE_MOON_ZORA_TRIAL,               0x8800},
     {EntranceType::MoonTrial, THE_MOON_ZORA_TRIAL,             THE_MOON_TREE_ROOM,                TRIAL_EXIT_INDEX + 0x20}},
    {{EntranceType::MoonTrial, THE_MOON_TREE_ROOM,              THE_MOON_LINK_TRIAL_ENTRANCE,      0xC600},
     {EntranceType::MoonTrial, THE_MOON_LINK_TRIAL_ENTRANCE,    THE_MOON_TREE_ROOM,                TRIAL_EXIT_INDEX + 0x30}},

    //Front doors of the rooms inside Pirates' Fortress
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_INTERIOR,        PIRATE_FORTRESS_HOOKSHOT_ROOM,     0x4000},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_HOOKSHOT_ROOM,   PIRATE_FORTRESS_INTERIOR,          0x2210}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_INTERIOR,        PIRATE_FORTRESS_HOOKSHOT_ROOM_TOP, 0x4010},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_HOOKSHOT_ROOM_TOP,PIRATE_FORTRESS_INTERIOR,          0x2220}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_INTERIOR,        PIRATE_FORTRESS_GUARD_ROOM,        0x4020},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_GUARD_ROOM,      PIRATE_FORTRESS_INTERIOR,          0x2230}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_INTERIOR,        PIRATE_FORTRESS_BARREL_MAZE,       0x4040},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_BARREL_MAZE,     PIRATE_FORTRESS_INTERIOR,          0x2250}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_INTERIOR,        PIRATE_FORTRESS_LAVA_ROOM,         0x4060},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_LAVA_ROOM,       PIRATE_FORTRESS_INTERIOR,          0x2270}},
    //Back doors of the egg rooms. The ledges they lead to can only be reached through them.
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_GUARD_EGG_ROOM,  PIRATE_FORTRESS_GUARD_BALCONY,     0x2240},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_GUARD_BALCONY,   PIRATE_FORTRESS_GUARD_EGG_ROOM,    0x4030}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_BARREL_EGG_ROOM, PIRATE_FORTRESS_BARREL_BALCONY,    0x2260},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_BARREL_BALCONY,  PIRATE_FORTRESS_BARREL_EGG_ROOM,   0x4050}},
    {{EntranceType::PirateRoom, PIRATE_FORTRESS_LAVA_EGG_ROOM,   PIRATE_FORTRESS_LAVA_BALCONY,      0x2280},
     {EntranceType::PirateRoom, PIRATE_FORTRESS_LAVA_BALCONY,    PIRATE_FORTRESS_LAVA_EGG_ROOM,     0x4070}},


    //Buildings with two doors, each door its own entrance: once shuffled, the building joins two places
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN,                      STOCKPOTINN,                       0xBC00},
     {EntranceType::SpecialInterior, STOCKPOTINN,                       E_CLOCK_TOWN,                      0xD290}},
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN_INN_BALCONY,          STOCKPOTINN_UPSTAIRS,              0xBC10},
     {EntranceType::SpecialInterior, STOCKPOTINN_UPSTAIRS,              E_CLOCK_TOWN_INN_BALCONY,          0xD2A0}},
    {{EntranceType::SpecialInterior, E_CLOCK_TOWN,                      CLOCK_TOWN_BOMBERS_HIDEOUT,        0x4C00},
     {EntranceType::SpecialInterior, CLOCK_TOWN_BOMBERS_HIDEOUT,        E_CLOCK_TOWN,                      0xD220}},
    {{EntranceType::SpecialInterior, TERMINA_FIELD_OUTSIDE_OBSERVATORY, CLOCK_TOWN_OBSERVATORY,            0x4C10},
     {EntranceType::SpecialInterior, CLOCK_TOWN_OBSERVATORY,            TERMINA_FIELD_OUTSIDE_OBSERVATORY, 0x5490}},

    //Borders between two outdoor areas, shuffled in both directions
    {{EntranceType::Overworld,     N_CLOCK_TOWN,                    E_CLOCK_TOWN,                      0xD250},
     {EntranceType::Overworld,     E_CLOCK_TOWN,                    N_CLOCK_TOWN,                      0xD610}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN,                    N_CLOCK_TOWN,                      0xD620},
     {EntranceType::Overworld,     N_CLOCK_TOWN,                    S_CLOCK_TOWN,                      0xD840}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN,                    E_CLOCK_TOWN,                      0xD210},
     {EntranceType::Overworld,     E_CLOCK_TOWN,                    S_CLOCK_TOWN,                      0xD870}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN,                    W_CLOCK_TOWN,                      0xD410},
     {EntranceType::Overworld,     W_CLOCK_TOWN,                    S_CLOCK_TOWN,                      0xD850}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN_UPPER,              E_CLOCK_TOWN,                      0xD230},
     {EntranceType::Overworld,     E_CLOCK_TOWN,                    S_CLOCK_TOWN_UPPER,                0xD820}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN_UPPER,              W_CLOCK_TOWN,                      0xD420},
     {EntranceType::Overworld,     W_CLOCK_TOWN,                    S_CLOCK_TOWN_UPPER,                0xD830}},
    {{EntranceType::Overworld,     S_CLOCK_TOWN,                    LAUNDRY_POOL,                      0xDA00},
     {EntranceType::Overworld,     LAUNDRY_POOL,                    S_CLOCK_TOWN,                      0xD860}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   N_CLOCK_TOWN,                      0xD600},
     {EntranceType::Overworld,     N_CLOCK_TOWN,                    TERMINA_FIELD,                     0x5480}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   E_CLOCK_TOWN,                      0xD200},
     {EntranceType::Overworld,     E_CLOCK_TOWN,                    TERMINA_FIELD,                     0x5470}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   W_CLOCK_TOWN,                      0xD400},
     {EntranceType::Overworld,     W_CLOCK_TOWN,                    TERMINA_FIELD,                     0x5400}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   S_CLOCK_TOWN,                      0xD810},
     {EntranceType::Overworld,     S_CLOCK_TOWN,                    TERMINA_FIELD,                     0x5460}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   ROAD_TO_SOUTHERN_SWAMP,            0x7A00},
     {EntranceType::Overworld,     ROAD_TO_SOUTHERN_SWAMP,          TERMINA_FIELD,                     0x5410}},
    {{EntranceType::Overworld,     TERMINA_FIELD_BEHIND_ICICLES,    PATH_TO_MOUNTAIN_VILLAGE,          0x3200},
     {EntranceType::Overworld,     PATH_TO_MOUNTAIN_VILLAGE,        TERMINA_FIELD_BEHIND_ICICLES,      0x5430}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   MILK_ROAD,                         0x3E00},
     {EntranceType::Overworld,     MILK_ROAD,                       TERMINA_FIELD,                     0x5450}},
    {{EntranceType::Overworld,     TERMINA_FIELD_GREAT_BAY_FENCE,   GREAT_BAY_COAST,                   0x6800},
     {EntranceType::Overworld,     GREAT_BAY_COAST,                 TERMINA_FIELD_GREAT_BAY_FENCE,     0x5420}},
    {{EntranceType::Overworld,     TERMINA_FIELD,                   ROAD_TO_IKANA,                     0xA000},
     {EntranceType::Overworld,     ROAD_TO_IKANA,                   TERMINA_FIELD,                     0x5440}},
    {{EntranceType::Overworld,     ROAD_TO_SOUTHERN_SWAMP,          SOUTHERN_SWAMP_TERMINA_SIDE,       0x8400},
     {EntranceType::Overworld,     SOUTHERN_SWAMP_TERMINA_SIDE,     ROAD_TO_SOUTHERN_SWAMP,            0x7A10}},
    {{EntranceType::Overworld,     SOUTHERN_SWAMP_TERMINA_SIDE,     MYSTERY_WOODS,                     0xC200},
     {EntranceType::Overworld,     MYSTERY_WOODS,                   SOUTHERN_SWAMP_TERMINA_SIDE,       0x8470}},
    {{EntranceType::Overworld,     SOUTHERN_SWAMP_PALACE_SIDE,      DEKU_PALACE,                       0x5000},
     {EntranceType::Overworld,     DEKU_PALACE,                     SOUTHERN_SWAMP_PALACE_SIDE,        0x8430}},
    {{EntranceType::Overworld,     SOUTHERN_SWAMP_TOP,              DEKU_PALACE_LEDGE,                 0x5050},
     {EntranceType::Overworld,     DEKU_PALACE_LEDGE,               SOUTHERN_SWAMP_TOP,                0x8440}},
    {{EntranceType::Overworld,     SOUTHERN_SWAMP_TOP_WOODFALL_SIDE,WOODFALL,                          0x8600},
     {EntranceType::Overworld,     WOODFALL,                        SOUTHERN_SWAMP_TOP_WOODFALL_SIDE,  0x8420}},
    {{EntranceType::Overworld,     PATH_TO_MOUNTAIN_VILLAGE_UPPER,  MOUNTAIN_VILLAGE,                  0x9A60},
     {EntranceType::Overworld,     MOUNTAIN_VILLAGE,                PATH_TO_MOUNTAIN_VILLAGE_UPPER,    0x3210}},
    {{EntranceType::Overworld,     MOUNTAIN_VILLAGE,                TWIN_ISLANDS,                      0xB400},
     {EntranceType::Overworld,     TWIN_ISLANDS,                    MOUNTAIN_VILLAGE,                  0x9A20}},
    {{EntranceType::Overworld,     TWIN_ISLANDS,                    GORON_VILLAGE,                     0x9400},
     {EntranceType::Overworld,     GORON_VILLAGE,                   TWIN_ISLANDS,                      0xB410}},
    {{EntranceType::Overworld,     MOUNTAIN_VILLAGE,                ROAD_TO_SNOWHEAD,                  0xB000},
     {EntranceType::Overworld,     ROAD_TO_SNOWHEAD,                MOUNTAIN_VILLAGE,                  0x9A40}},
    {{EntranceType::Overworld,     ROAD_TO_SNOWHEAD_UPPER,          SNOWHEAD,                          0xB200},
     {EntranceType::Overworld,     SNOWHEAD,                        ROAD_TO_SNOWHEAD_UPPER,            0xB010}},
    {{EntranceType::Overworld,     MILK_ROAD,                       ROMANI_RANCH,                      0x6400},
     {EntranceType::Overworld,     ROMANI_RANCH,                    MILK_ROAD,                         0x3E10}},
    {{EntranceType::Overworld,     MILK_ROAD,                       GORMAN_TRACK,                      0xCE00},
     {EntranceType::Overworld,     GORMAN_TRACK,                    MILK_ROAD,                         0x3E30}},
    {{EntranceType::Overworld,     GREAT_BAY_COAST,                 ZORA_CAPE,                         0x6A00},
     {EntranceType::Overworld,     ZORA_CAPE,                       GREAT_BAY_COAST,                   0x6810}},
    {{EntranceType::Overworld,     ZORA_CAPE_UNDERWATER,            ZORA_HALL,                         0x6000},
     {EntranceType::Overworld,     ZORA_HALL,                       ZORA_CAPE_UNDERWATER,              0x6A10}},
    {{EntranceType::Overworld,     ZORA_CAPE_PENINSULA,             ZORA_HALL_BACK_ENTRANCE,           0x6010},
     {EntranceType::Overworld,     ZORA_HALL_BACK_ENTRANCE,         ZORA_CAPE_PENINSULA,               0x6A20}},
    {{EntranceType::Overworld,     ROAD_TO_IKANA_BEHIND_FENCE,      IKANA_GRAVEYARD,                   0x8000},
     {EntranceType::Overworld,     IKANA_GRAVEYARD,                 ROAD_TO_IKANA_BEHIND_FENCE,        0xA020}},
    {{EntranceType::Overworld,     ROAD_TO_IKANA_CANYON_SIDE,       IKANA_CANYON,                      0x2000},
     {EntranceType::Overworld,     IKANA_CANYON,                    ROAD_TO_IKANA_CANYON_SIDE,         0xA010}},
    {{EntranceType::Overworld,     IKANA_CANYON_UPPER,              STONE_TOWER,                       0xAA00},
     {EntranceType::Overworld,     STONE_TOWER,                     IKANA_CANYON_UPPER,                0x2030}},
  };

  for (size_t i = 0; i < grottos.size(); i++) {
    const Grotto& grotto = grottos[i];
    entranceShuffleTable.push_back({
      {EntranceType::Grotto, grotto.outside, grotto.region, static_cast<u16>(GROTTO_INDEX + i)},
      {EntranceType::Grotto, grotto.region, grotto.outside, static_cast<u16>(GROTTO_RETURN_INDEX + i)},
    });
  }

  //Boss doors are one-way
  const std::array<u16, BLUE_WARP_OVERRIDES_COUNT> bossIndexes = {0x3800, 0x8200, 0x6600, 0xB800};
  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    entranceShuffleTable.push_back({
      {EntranceType::Boss, blueWarpDungeons[i].bossDoor, blueWarpDungeons[i].bossRoom, bossIndexes[i]},
      {EntranceType::Boss, NONE, NONE, 0},
    });
  }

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

  //boss doors
  if (Settings::ShuffleBossEntrances) {
    entrancePools[EntranceType::Boss] = GetShuffleableEntrances(EntranceType::Boss);
  }

  //interior entrances
  if (Settings::ShuffleInteriorEntrances) {
    entrancePools[EntranceType::Interior] = GetShuffleableEntrances(EntranceType::Interior);
    if (Settings::ShuffleInteriorEntrances.Is((u8)InteriorEntrancesSetting::All)) {
      AddElementsToPool(entrancePools[EntranceType::Interior], GetShuffleableEntrances(EntranceType::SpecialInterior));
    }
  }

  const auto addToPool = [&](const Option& setting, EntranceType type, EntranceType joinedType) {
    if (setting.Is((u8)EntrancePoolSetting::Off)) {
      return;
    }
    const bool isJoining = setting.IsNot((u8)EntrancePoolSetting::Themselves);
    AddElementsToPool(entrancePools[isJoining ? joinedType : type], GetShuffleableEntrances(type));
  };
  addToPool(Settings::ShuffleShopEntrances, EntranceType::Shop, EntranceType::Interior);
  addToPool(Settings::ShuffleFountainEntrances, EntranceType::FairyFountain, EntranceType::Interior);
  if (Settings::ShuffleClockTowerEntrance && entrancePools.count(EntranceType::Interior) > 0) {
    AddElementsToPool(entrancePools[EntranceType::Interior], GetShuffleableEntrances(EntranceType::ClockTower));
  }

  //grotto entrances
  if (Settings::ShuffleGrottoEntrances) {
    entrancePools[EntranceType::Grotto] = GetShuffleableEntrances(EntranceType::Grotto);
  }

  //special areas
  if (Settings::ShuffleSpecialAreaEntrances) {
    entrancePools[EntranceType::SpecialArea] = GetShuffleableEntrances(EntranceType::SpecialArea);
  }
  addToPool(Settings::ShuffleMoonTrialEntrances, EntranceType::MoonTrial, EntranceType::SpecialArea);

  //rooms inside Pirates' Fortress
  if (Settings::ShufflePirateRoomEntrances) {
    entrancePools[EntranceType::PirateRoom] = GetShuffleableEntrances(EntranceType::PirateRoom);
  }

  //overworld entrances
  if (Settings::ShuffleOverworldEntrances) {
    entrancePools[EntranceType::Overworld] = GetShuffleableEntrances(EntranceType::Overworld, false);
  }

  //combine the pools when mixing
  if (Settings::MixEntrancePools) {
    std::vector<EntranceType> typesToMix = {EntranceType::Dungeon, EntranceType::Interior, EntranceType::Grotto,
                                            EntranceType::SpecialArea, EntranceType::PirateRoom};
    if (Settings::MixEntrancePools.Is((u8)MixEntrancePoolsSetting::Everything)) {
      typesToMix.push_back(EntranceType::Overworld);
    }
    FilterAndEraseFromPool(typesToMix, [&](EntranceType type){return entrancePools.count(type) == 0;});
    if (typesToMix.size() > 1) {
      std::vector<Entrance*> mixedPool = {};
      for (EntranceType type : typesToMix) {
        for (Entrance* entrance : entrancePools[type]) {
          if (type != EntranceType::Overworld) {
            mixedPool.push_back(entrance);
          } else if (entrance->IsPrimary()) {
            //Add one side of each border. A random side gives both sides a chance to lead inside.
            mixedPool.push_back(Random(0, 2) == 0 ? entrance : entrance->GetReverse());
          }
        }
        entrancePools.erase(type);
      }
      entrancePools[EntranceType::All] = mixedPool;
    }
  }

  //Set shuffled entrances as such
  for (auto& pool : entrancePools) {
    for (Entrance* entrance : pool.second) {
      entrance->SetAsShuffled();
      if (entrance->GetReverse() != nullptr) {
        entrance->GetReverse()->SetAsShuffled();
      }
    }
  }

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
  //Shuffle the mixed pool before the separate ones. Its unplaced doors count as access to Upper Ikana,
  //so shuffling fountains first can put the magic fountain behind a door that needs magic.
  std::vector<EntranceType> shuffleOrder = {};
  for (auto& pool : entrancePools) {
    shuffleOrder.push_back(pool.first);
  }
  std::stable_partition(shuffleOrder.begin(), shuffleOrder.end(), [&](EntranceType type){
    return type == EntranceType::All || (type == EntranceType::Boss && entrancePools.count(EntranceType::All) > 0);
  });
  for (EntranceType type : shuffleOrder) {
    if (entrancePools.count(type) > 0 && !ShuffleEntrancePool(entrancePools[type], targetEntrancePools[type])) {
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
    case 0x6850: return {0x68C0, 0x7040}; //Thrown out of Pirates' Fortress, by guards outside and inside
    case 0x8450: return {0x0C50}; //Thrown out of the potion shop once the swamp is clean
    //The clean swamp and the spring versions of the mountain areas are scenes of their own
    case 0x8400: return {0x0C00};
    case 0x8420: return {0x0C20};
    case 0x8430: return {0x0C30};
    case 0x8440: return {0x0C40};
    case 0x8470: return {0x0C70};
    case 0x9400: return {0x8A00};
    case 0x9A20: return {0xAE20};
    case 0x9A40: return {0xAE40};
    case 0x9A60: return {0xAE60};
    case 0xB400: return {0xB600};
    case 0xB410: return {0xB610};
    default:     return {};
  }
}

std::string RegionNameWithout(const Area* region, const std::string& suffix) {
  const std::string& name = region->regionName;
  if (name.length() > suffix.length() && name.compare(name.length() - suffix.length(), suffix.length(), suffix) == 0) {
    return name.substr(0, name.length() - suffix.length());
  }
  return name;
}

std::string GetBossName(AreaKey bossRoom) {
  for (const BlueWarpDungeon& dungeon : blueWarpDungeons) {
    if (dungeon.bossRoom == bossRoom) {
      return dungeon.boss;
    }
  }
  return "";
}

//Areas that share two borders need the side named too
static std::string GetOverworldName(const Entrance* side) {
  const std::string& scene = side->GetParentRegion()->scene;
  switch (side->GetParentRegionKey()) {
    case S_CLOCK_TOWN_UPPER:     return scene + " (upper)";
    case SOUTHERN_SWAMP_TOP:     return scene + " (upper)";
    case DEKU_PALACE_LEDGE:      return scene + " (upper)";
    case ZORA_CAPE_UNDERWATER:   return scene + " (water)";
    case ZORA_CAPE_PENINSULA:    return scene + " (land)";
    case ZORA_HALL:              return scene + " (water)";
    case ZORA_HALL_BACK_ENTRANCE: return scene + " (land)";
    default:                     return scene;
  }
}

//What the spoiler log and the in-game tracker call this door
static std::string GetSpecialAreaName(const Area* region) {
  for (const char* suffix : {" Entrance", " Exterior", " Shortcut"}) {
    const std::string name = RegionNameWithout(region, suffix);
    if (name != region->regionName) {
      return name;
    }
  }
  return region->regionName;
}

std::string GetEntranceSpoilerName(const Entrance* entrance) {
  if (entrance->GetType() == EntranceType::SpecialArea || entrance->GetType() == EntranceType::MoonTrial) {
    return entrance->IsPrimary() ? GetSpecialAreaName(entrance->GetReverse()->GetParentRegion()) + " door"
                                 : GetSpecialAreaName(entrance->GetParentRegion()) + " exit";
  }
  if (entrance->GetType() == EntranceType::Dungeon) {
    return RegionNameWithout(entrance->GetParentRegion(), " Entrance") + (entrance->IsPrimary() ? " door" : " exit");
  }
  if (entrance->GetType() == EntranceType::Boss) {
    for (const BlueWarpDungeon& dungeon : blueWarpDungeons) {
      if (dungeon.bossDoor == entrance->GetParentRegionKey()) {
        return RegionNameWithout(AreaTable(dungeon.bossRoom), " Boss Room") + " boss door";
      }
    }
  }
  if (entrance->GetType() == EntranceType::Overworld) {
    return GetOverworldName(entrance) + " to " + GetOverworldName(entrance->GetReverse());
  }
  if (!entrance->IsPrimary()) {
    return entrance->GetParentRegion()->regionName + " exit";
  }
  //Many of these share a region outside, so name them after what they lead to in the vanilla game
  return entrance->GetReverse()->GetParentRegion()->regionName +
         (entrance->GetType() == EntranceType::Grotto ? " hole" : " door");
}

std::string GetEntranceSpoilerDestination(const Entrance* entrance) {
  const Entrance* replacement = entrance->GetReplacement();
  if (replacement->GetType() == EntranceType::Dungeon) {
    return RegionNameWithout(entrance->GetConnectedRegion(), " Entrance");
  }
  if (entrance->GetType() == EntranceType::Boss) {
    return GetBossName(entrance->GetConnectedRegionKey());
  }
  if (replacement->GetType() == EntranceType::Overworld) {
    return GetOverworldName(replacement->GetReverse()) + " from " + GetOverworldName(replacement);
  }
  const std::string& destination = entrance->GetConnectedRegion()->regionName;
  if (replacement->IsPrimary()) {
    return replacement->GetType() == EntranceType::SpecialArea || replacement->GetType() == EntranceType::MoonTrial ? GetSpecialAreaName(entrance->GetConnectedRegion()) : destination;
  }
  if (replacement->GetType() == EntranceType::PirateRoom) {
    const std::string prefix = "Pirates Fortress ";
    return prefix + "(" + GetEntranceSpoilerName(replacement->GetReverse()).substr(prefix.size()) + ")";
  }
  return destination + " (" + GetEntranceSpoilerName(replacement->GetReverse()) + ")";
}

static u16 AddTrackerString(size_t& used, const std::string& text) {
  constexpr size_t LONGEST_TEXT = 49; //What fits on the bottom screen
  const std::string shown = text.substr(0, LONGEST_TEXT);
  if (used + shown.size() + 1 > ENTRANCE_TRACKER_STRING_SIZE) {
    return 0; //Offset of the empty string
  }
  const size_t offset = used;
  shown.copy(&entranceTracker.stringData[offset], shown.size());
  used += shown.size() + 1;
  return offset;
}

//One row per shuffled door. Returns each door's row number, counted from 1. The way out of a building
//belongs to the row of the door it leads to, and so does the way back over a border.
static std::map<const Entrance*, u16> CreateEntranceTracker() {
  std::map<const Entrance*, u16> rows = {};
  size_t used = 1;
  for (Entrance* entrance : GetShuffleableEntrances(EntranceType::All, false)) {
    if (!entrance->IsPrimary() && entrance->GetType() != EntranceType::Overworld) {
      continue;
    }
    //The row of the door that leads to this border already lists it
    if (entrance->GetType() == EntranceType::Overworld && entrance->IsShuffled() &&
        entrance->GetReplacement()->GetType() != EntranceType::Overworld && !entrance->GetReplacement()->IsPrimary()) {
      continue;
    }
    if (!entrance->IsShuffled() || rows.count(entrance) > 0 || entranceTracker.rowCount >= SAVEFILE_ENTRANCES_MAX) {
      continue;
    }
    auto& row = entranceTracker.rows[entranceTracker.rowCount++];
    row.doorStrOffset = AddTrackerString(used, GetEntranceSpoilerName(entrance));
    row.leadsToStrOffset = AddTrackerString(used, GetEntranceSpoilerDestination(entrance));
    rows[entrance] = entranceTracker.rowCount;
    if (entrance->GetReplacement()->GetReverse() != nullptr) {
      rows[entrance->GetReplacement()->GetReverse()] = entranceTracker.rowCount;
    }
  }
  return rows;
}

//Create the set of entrances that will be overridden
void CreateEntranceOverrides() {
  entranceOverrides.clear();
  grottoOverrides.clear();
  grottoDestinations = {};
  grottoReturns = {};
  entranceTracker = {};
  blueWarpOverrides = {};
  if (noRandomEntrances) {
    return;
  }
  PlacementLog_Msg("\nCREATING ENTRANCE OVERRIDES\n");
  auto allShuffleableEntrances = GetShuffleableEntrances(EntranceType::All, false);
  auto trackerRows = CreateEntranceTracker();

  for (size_t i = 0; i < grottos.size(); i++) {
    const Grotto& grotto = grottos[i];
    grottoDestinations[i] = {
      .entrance = grotto.entrance,
      .exit = 0,
      .data = grotto.data,
    };
    grottoReturns[i] = {
      .entrance = grotto.returnEntrance,
      .pos = {grotto.pos[0], grotto.pos[1], grotto.pos[2]},
      .yaw = static_cast<s16>(grotto.degrees * 0x10000 / 360),
      .room = grotto.room,
    };
  }

  for (Entrance* entrance : allShuffleableEntrances) {

    //Double-check to make sure the entrance is actually shuffled
    if (!entrance->IsShuffled()) {
      continue;
    }

    auto message = "Setting " + entrance->to_string() + "\n";
    PlacementLog_Msg(message);

    u16 originalIndex = entrance->GetIndex();
    u16 replacementIndex = entrance->GetReplacement()->GetIndex();
    const u16 trackerRow = trackerRows[entrance];

    if (entrance->GetType() == EntranceType::Grotto && entrance->IsPrimary()) {
      const Grotto& hole = grottos[originalIndex - GROTTO_INDEX];
      const bool leadsToGrotto = entrance->GetReplacement()->GetType() == EntranceType::Grotto;
      const Grotto* destination = leadsToGrotto ? &grottos[replacementIndex - GROTTO_INDEX] : nullptr;
      grottoOverrides.push_back({
        .entrance = hole.entrance,
        .override = leadsToGrotto ? destination->entrance : replacementIndex,
        .data = hole.data,
        .overrideData = leadsToGrotto ? destination->data : static_cast<u8>(0),
        .trackerRow = trackerRow,
      });
      continue;
    }
    if (entrance->GetType() == EntranceType::Grotto) {
      const size_t grotto = originalIndex - GROTTO_RETURN_INDEX;
      const u16 beanGrottoExit = GetBeanGrottoExit(grottos[grotto].region);
      if (beanGrottoExit == 0) {
        //The game handles returning to a hole
        if (entrance->GetReplacement()->GetType() != EntranceType::Grotto) {
          grottoDestinations[grotto].exit = replacementIndex;
        }
        continue;
      }
      originalIndex = beanGrottoExit;
    }

    //Doors that kept their own destination are listed too, so the tracker notices them being used
    entranceOverrides.push_back({
      .index = originalIndex,
      .override = replacementIndex,
      .flags = 0,
      .trackerRow = trackerRow,
    });
    //Other indexes the game uses for the same door lead to the same replacement
    for (u16 alias : GetEntranceAliases(originalIndex)) {
      entranceOverrides.push_back({
        .index = alias,
        .override = originalIndex == replacementIndex ? alias : replacementIndex,
        .flags = 0,
        .trackerRow = trackerRow,
      });
    }

    message = "\tOriginal: " + std::to_string(originalIndex) + "\n";
    PlacementLog_Msg(message);
    message = "\tReplacement " + std::to_string(replacementIndex) + "\n";
    PlacementLog_Msg(message);
  }

  if (Settings::ShuffleDungeonEntrances || Settings::ShuffleBossEntrances) {
    constexpr u16 PRINCESS_ROOM_EXIT = 0x8630;
    const AreaKey outside = GetBossOutside(blueWarpDungeons[0]);
    entranceOverrides.push_back({
      .index = PRINCESS_ROOM_EXIT,
      .override = outside == WOODFALL ? PRINCESS_ROOM_EXIT : GetBlueWarpIndex(blueWarpDungeons[0], outside),
      .flags = 0,
      .trackerRow = trackerRows[GetDungeonExit(GetBossTemple(WOODFALL_TEMPLE_BOSS_ROOM)->entrance)],
    });
  }

  for (size_t i = 0; i < blueWarpDungeons.size(); i++) {
    const AreaKey outside = GetBossOutside(blueWarpDungeons[i]);
    if (outside != blueWarpDungeons[i].outside) {
      blueWarpOverrides[i] = GetBlueWarpIndex(blueWarpDungeons[i], outside);
    }
  }
}

//For a shuffled boss's room, the region with the door that leads to it. Other regions are returned as they are.
AreaKey GetBossDoorRegion(AreaKey region) {
  if (noRandomEntrances) {
    return region;
  }
  const BlueWarpDungeon* temple = GetBossTemple(region);
  return temple == nullptr || temple->bossRoom == region ? region : temple->bossDoor;
}

//Replaces the locations of a temple's own boss with those of the boss that is now in it
std::vector<LocationKey> SwapBossLocations(const std::vector<LocationKey>& dungeonLocations) {
  if (noRandomEntrances) {
    return dungeonLocations;
  }
  std::vector<LocationKey> swapped = {};
  for (LocationKey loc : dungeonLocations) {
    const AreaKey region = Location(loc)->GetParentRegionKey();
    size_t boss = 0;
    while (boss < blueWarpDungeons.size() && blueWarpDungeons[boss].bossRoom != region) {
      boss++;
    }
    if (boss == blueWarpDungeons.size()) {
      swapped.push_back(loc);
      continue;
    }
    const AreaKey newRoom = bossDoors[boss]->GetConnectedRegionKey();
    if (newRoom == region) {
      swapped.push_back(loc);
      continue;
    }
    for (const LocationAccess& access : AreaTable(newRoom)->locations) {
      if (std::find(swapped.begin(), swapped.end(), access.GetLocation()) == swapped.end()) {
        swapped.push_back(access.GetLocation());
      }
    }
  }
  return swapped;
}

std::vector<Entrance*> GetBlueWarpExits() {
  return std::vector<Entrance*>(blueWarpExits.begin(), blueWarpExits.end());
}

Entrance* GetPrincessRoomExit() {
  return princessRoomExit;
}

std::vector<std::list<Entrance*>> playthroughEntrances;
