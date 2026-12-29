#include "patch.hpp"

#include "cosmetics.hpp"
#include "custom_messages.hpp"
#include "custom_music.hpp"
#include "music.hpp"
#include "shops.hpp"
#include "sound_effects.hpp"
#include "spoiler_log.hpp"
#include "entrance.hpp"
#include "item_location.hpp"
#include "utils.hpp"

#include <array>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

// For specification on the IPS file format, visit: https://zerosoft.zophar.net/ips.php

bool WritePatch(u32 patchOffset, s32 patchSize, char* patchDataPtr, Handle& code, u32& bytesWritten, u32& totalRW, char* buf) {

  //patch sizes greater than PATCH_SIZE_MAX have to be split up due to IPS patching specifications
  while (patchSize > 0) {
    // Write patch offset address to code
    buf[0] = (patchOffset >> 16) & 0xFF;
    buf[1] = (patchOffset >> 8) & 0xFF;
    buf[2] = (patchOffset) & 0xFF;
    if (!R_SUCCEEDED(FSFILE_Write(code, &bytesWritten, totalRW, buf, 3, FS_WRITE_FLUSH))) {
      return false;
    }
    totalRW += 3;

    // Write patch size to code
    u32 newPatchSize = (patchSize > PATCH_SIZE_MAX) ? PATCH_SIZE_MAX : patchSize;
    buf[0] = (newPatchSize >> 8) & 0xFF;
    buf[1] = (newPatchSize) & 0xFF;
    if (!R_SUCCEEDED(FSFILE_Write(code, &bytesWritten, totalRW, buf, 2, FS_WRITE_FLUSH))) {
      return false;
    }
    totalRW += 2;

    // Write patch data to code
    if (!R_SUCCEEDED(FSFILE_Write(code, &bytesWritten, totalRW, patchDataPtr, newPatchSize, FS_WRITE_FLUSH))) {
      return false;
    }
    totalRW += newPatchSize;

    patchDataPtr += PATCH_SIZE_MAX;
    patchOffset += PATCH_SIZE_MAX;
    patchSize -= PATCH_SIZE_MAX;
  }
  #ifdef ENABLE_DEBUG
    CitraPrint(std::to_string(totalRW));
  #endif
  return true;
}
/*
void WriteFloatToBuffer(std::vector<char>& buffer, float f, size_t offset) {
  memcpy(buffer.data() + offset, &f, sizeof(float));
}
*/
bool WriteAllPatches() {
  Result res = 0;
  FS_Archive sdmcArchive = 0;
  Handle code;
  u32 bytesWritten = 0;
  u32 totalRW = 0;
  char buf[512];
  std::string lumaSdDir = "/luma/titles/0004000000125500";
  if (Settings::RegionSelect){
    lumaSdDir = "/luma/titles/0004000000125600";
  }

  // Open SD archive
  if (!R_SUCCEEDED(res = FSUSER_OpenArchive(&sdmcArchive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) {
    return false;
  }

  //Create necessary folders where patch files need to go (if they don't exist);
  //Create the luma directory if it doesn't exist (on citra)
  FSUSER_CreateDirectory(sdmcArchive, fsMakePath(PATH_ASCII, "/luma"), FS_ATTRIBUTE_DIRECTORY);
  //Create the titles directory if it doesn't exist
  FSUSER_CreateDirectory(sdmcArchive, fsMakePath(PATH_ASCII, "/luma/titles"), FS_ATTRIBUTE_DIRECTORY);
  //Create the 0004000000125500 OR 0004000000125600 directory if it doesn't exist (mm3d game id: NA/EUR)
  FSUSER_CreateDirectory(sdmcArchive, fsMakePath(PATH_ASCII, lumaSdDir.c_str()), FS_ATTRIBUTE_DIRECTORY);
  //Create the romfs directory if it doesn't exist (for LayeredFS)
  FSUSER_CreateDirectory(sdmcArchive, fsMakePath(PATH_ASCII, (lumaSdDir + "/romfs").c_str()), FS_ATTRIBUTE_DIRECTORY);
  //Create the actors directory if it doesn't exist
  FSUSER_CreateDirectory(sdmcArchive, fsMakePath(PATH_ASCII, (lumaSdDir + "/romfs/actors").c_str()), FS_ATTRIBUTE_DIRECTORY);
  /*romfs is used to get files from the romfs folder.This allows us to copy
  //from basecode and write the exheader without the user needing to worry about
  //placing them manually on their SD card.*/
  Result rc = romfsInit();
  if (rc) {
    printf("\nromfsInit: %08lX\n", rc);
  }

  /*--------------------------
  |       basecode.ips       |
  --------------------------*/
  // Delete code.ips if it exists
  FSUSER_DeleteFile(sdmcArchive, fsMakePath(PATH_ASCII, (lumaSdDir + "/code.ips").c_str()));

  // Open code.ips
  if (!R_SUCCEEDED(res = FSUSER_OpenFile(&code, sdmcArchive, fsMakePath(PATH_ASCII, (lumaSdDir + "/code.ips").c_str()), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
    return false;
  }

  // Copy basecode to code
  const char* basecodeFile = Settings::Version.Value<u8>() == 0 ? "romfs:/basecode.ips" : "romfs:/basecode1.1.ips";
  if (auto basecode = FILEPtr{std::fopen(basecodeFile, "r"), std::fclose}) {
    // obtain basecode.ips file size
    fseek(basecode.get(), 0, SEEK_END);
    const auto lSize = static_cast<size_t>(ftell(basecode.get()));
    rewind(basecode.get());

    // copy basecode.ips into the buffer
    std::vector<char> buffer(lSize);
    fread(buffer.data(), 1, buffer.size(), basecode.get());

    // Write the buffer to code.ips
    if (!R_SUCCEEDED(res = FSFILE_Write(code, &bytesWritten, totalRW, buffer.data(), buffer.size(), FS_WRITE_FLUSH))) {
      return false;
    }

    totalRW += bytesWritten - 3; // -3 to overwrite EOF
    #ifdef ENABLE_DEBUG
      CitraPrint(std::to_string(totalRW));
    #endif
  }

  /*--------------------------
  |      rItemOverrides      |
  --------------------------*/
  
  u32 patchOffset = V_TO_P(RITEMOVERRIDES_ADDR);
  s32 patchSize = sizeof(ItemOverride) * overrides.size();
  ItemOverride ovrPatchData[overrides.size()] = {};
  //generate override data
  size_t i = 0;
  for (const auto& override : overrides) {
    ovrPatchData[i] = override;
    i++;
  }
   if (!WritePatch(patchOffset, patchSize, (char*)ovrPatchData, code, bytesWritten, totalRW, buf)) {
   return false;
  }

  /*--------------------------
  |    rEntranceOverrides    |
  --------------------------*/

  //The patch stops at the first all-zero entry, so always write one after the list.
  if (entranceOverrides.size() >= ENTRANCE_OVERRIDES_MAX_COUNT) {
    return false;
  }
  std::vector<rnd::EntranceOverride> eOvrPatchData(entranceOverrides);
  eOvrPatchData.push_back({0, 0, 0, 0});
  patchOffset = V_TO_P(RENTRANCEOVERRIDES_ADDR);
  patchSize = sizeof(rnd::EntranceOverride) * eOvrPatchData.size();
  if (!WritePatch(patchOffset, patchSize, (char*)eOvrPatchData.data(), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  if (grottoOverrides.size() >= GROTTO_OVERRIDES_MAX_COUNT) {
    return false;
  }
  std::vector<rnd::GrottoOverride> grottoPatchData(grottoOverrides);
  grottoPatchData.push_back({0, 0, 0, 0, 0});
  patchOffset = V_TO_P(RGROTTOOVERRIDES_ADDR);
  patchSize = sizeof(rnd::GrottoOverride) * grottoPatchData.size();
  if (!WritePatch(patchOffset, patchSize, (char*)grottoPatchData.data(), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  patchOffset = V_TO_P(RGROTTOS_ADDR);
  patchSize = sizeof(rnd::GrottoDestination) * grottoDestinations.size();
  if (!WritePatch(patchOffset, patchSize, (char*)grottoDestinations.data(), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  patchOffset = V_TO_P(RGROTTORETURNS_ADDR);
  patchSize = sizeof(rnd::GrottoReturn) * grottoReturns.size();
  if (!WritePatch(patchOffset, patchSize, (char*)grottoReturns.data(), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  patchOffset = V_TO_P(GENTRANCETRACKER_ADDR);
  patchSize = sizeof(rnd::EntranceTracker);
  if (!WritePatch(patchOffset, patchSize, (char*)&entranceTracker, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  patchOffset = V_TO_P(RBLUEWARPOVERRIDES_ADDR);
  patchSize = sizeof(u16) * blueWarpOverrides.size();
  if (!WritePatch(patchOffset, patchSize, (char*)blueWarpOverrides.data(), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  /*-------------------------
  |     gSettingsContext    |
  --------------------------*/
  
   patchOffset = V_TO_P(GSETTINGSCONTEXT_ADDR);
   patchSize = sizeof(SettingsContext);
  //get the settings context
  SettingsContext ctx = Settings::FillContext();
  if (!WritePatch(patchOffset, patchSize, (char*)(&ctx), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  /*--------------------------
  |       gSpoilerData       |
  --------------------------*/
  
   patchOffset = V_TO_P(GSPOILERDATA_ADDR);
   patchSize = sizeof(SpoilerData);
  //Get the spoiler data
  const SpoilerData& spoilerData = GetSpoilerData();
  if (!WritePatch(patchOffset, patchSize, (char*)(&spoilerData), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  /*--------------------------------
  |     rScrubRandomItemPrices     |
  |     rScrubTextIdTable          |
  --------------------------------*/
/*
  std::array<u16, 11> rScrubTextIdTable{
    0x9014, 0x900F, 0x900A, 0x9028, 0x9032, 0x9028,
    0x9046, 0x9028, 0x9028, 0x9028, 0x9028
  };

  // Only fill prices in if random prices
  if (ctx.scrubsanity == SCRUBSANITY_RANDOM_PRICES) {
    // Create array of random prices
    std::array<s16, 11> rScrubRandomItemPrices{};
    for (i = 0; i < rScrubRandomItemPrices.size(); i++) {
      const s16 price = GetRandomScrubPrice();
      rScrubRandomItemPrices[i] = price;
      rScrubTextIdTable[i] = static_cast<u16>(0x9000 + static_cast<u16>(price));
    }

    // Write the patch for random scrub prices
    patchOffset = V_TO_P(RSCRUBRANDOMITEMPRICES_ADDR);
    patchSize = sizeof(rScrubRandomItemPrices);
    if (!WritePatch(patchOffset, patchSize, (char*)(&rScrubRandomItemPrices), code, bytesWritten, totalRW, buf)) {
      return false;
    }

  } else if (ctx.scrubsanity == SCRUBSANITY_AFFORDABLE) {
    //If affordable is set, write all text IDs as the 10 rupee price ID
    rScrubTextIdTable.fill(0x900A);
  }
  if (ctx.scrubsanity != SCRUBSANITY_OFF) {
    //Write the patch for the scrub text ID table
    patchOffset = V_TO_P(0x52236C); //this is the address of the base game's scrub textId table
    patchSize = sizeof(rScrubTextIdTable);
    if (!WritePatch(patchOffset, patchSize, (char*)(&rScrubTextIdTable), code, bytesWritten, totalRW, buf)) {
      return false;
    }
  }
  */
  /*---------------------------------
  |     rDungeonRewardOverrides     |
  ---------------------------------*/
/*
  // Write rDungeonRewardOverrides to the patch
  patchOffset = V_TO_P(RDUNGEONREWARDOVERRIDES_ADDR);
  patchSize = sizeof(Settings::rDungeonRewardOverrides);
  if (!WritePatch(patchOffset, patchSize, (char*)(&Settings::rDungeonRewardOverrides), code, bytesWritten, totalRW, buf)) {
    return false;
  }
  */
  /*--------------------------------
  |     rCustomMessageEntries      |
  --------------------------------*/

  std::pair<const char*, u32> messageEntriesInfo = CustomMessages::RawMessageData();

  // Write message entries to patch
  u32 messageEntriesOffset = V_TO_P(RCUSTOMMESSAGES_ADDR);
  s32 messageEntriesSize = messageEntriesInfo.second;
  if (!WritePatch(messageEntriesOffset, messageEntriesSize, (char*)messageEntriesInfo.first, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  messageEntriesInfo = CustomMessages::RawMessageTextData();
  messageEntriesOffset = V_TO_P(RCUSTOMMESSAGETEXTDATA_ADDR);
  messageEntriesSize = messageEntriesInfo.second;
  if (!WritePatch(messageEntriesOffset, messageEntriesSize, (char*)messageEntriesInfo.first, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  messageEntriesInfo = CustomMessages::RawMessageColData();
  messageEntriesOffset = V_TO_P(RCUSTOMMESSAGECOLDATA_ADDR);
  messageEntriesSize = messageEntriesInfo.second;
  if (!WritePatch(messageEntriesOffset, messageEntriesSize, (char*)messageEntriesInfo.first, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  messageEntriesInfo = CustomMessages::RawMessageIconData();
  messageEntriesOffset = V_TO_P(RCUSTOMMESSAGEICONDATA_ADDR);
  messageEntriesSize = messageEntriesInfo.second;
  if (!WritePatch(messageEntriesOffset, messageEntriesSize, (char*)messageEntriesInfo.first, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  messageEntriesInfo = CustomMessages::RawMessageDelayData();
  messageEntriesOffset = V_TO_P(RCUSTOMMESSAGEDELAYDATA_ADDR);
  messageEntriesSize = messageEntriesInfo.second;
  if (!WritePatch(messageEntriesOffset, messageEntriesSize, (char*)messageEntriesInfo.first, code, bytesWritten, totalRW, buf)) {
    return false;
  }

  // Write numCustomMessageEntries to code
  patchOffset = V_TO_P(NUMCUSTOMMESSAGEENTRIES_ADDR);
  patchSize = 4;
  u32 numCustomMessageEntriesData = CustomMessages::NumMessages();
  if (!WritePatch(patchOffset, patchSize, (char*)(&numCustomMessageEntriesData), code, bytesWritten, totalRW, buf)) {
    return false;
  }

  /*--------------------------------
  |         rBGMOverrides          |
  --------------------------------*/

  patchOffset = V_TO_P(RBGMOVERRIDES_ADDR);
  patchSize = sizeof(u32) * BGM_COUNT;
  if (!WritePatch(patchOffset, patchSize, (char *)Music::seqOverridesMusic.data(),
                  code, bytesWritten, totalRW, buf))
  {
    return false;
  }

  /*--------------------------------
  |          rBGMFanfares          |
  --------------------------------*/

  patchOffset = V_TO_P(RBGMFANFARES_ADDR);
  patchSize = sizeof(u8) * BGM_COUNT;
  if (!WritePatch(patchOffset, patchSize, (char *)Music::seqFanfaresMusic.data(),
                  code, bytesWritten, totalRW, buf))
  {
    return false;
  }

  /*--------------------------------
  |            rSfxData            |
  --------------------------------*/

  patchOffset = V_TO_P(RSFXDATA_ADDR);
  patchSize = sizeof(rnd::SfxData);
  if (!WritePatch(patchOffset, patchSize, (char *)&SFX::GetSfxData(), code, bytesWritten, totalRW, buf)) {
    return false;
  }
  /*--------------------------
  |           EOF            |
  --------------------------*/

  // Write EOF to code
  if (!R_SUCCEEDED(res = FSFILE_Write(code, &bytesWritten, totalRW, "EOF", 3, FS_WRITE_FLUSH | FS_WRITE_UPDATE_TIME))) {
    return false;
  }

  FSFILE_Close(code);

  /*--------------------------
  |       exheader.bin       |
  --------------------------*/

  // Get exheader for proper playOption
  const char * filePath;
  if (Settings::PlayOption.Value<u8>() == PATCH_CONSOLE) {
    filePath = "romfs:/exheader.bin";
  } else {
    filePath = "romfs:/exheader_citra.bin";
  }
  CopyFile(sdmcArchive, (lumaSdDir + "/exheader.bin").c_str(), filePath);

  /*-------------------
  | Custom Assets LZS |
  -------------------*/

  // Delete assets if it exists
  Handle customAssetsOut;
  const char *customAssetsInPath = "romfs:/zelda2_custom_data.gar.lzs";
  std::string customAssetsOutPath = lumaSdDir + "/romfs/actors/zelda2_custom_data.gar.lzs";
  FSUSER_DeleteFile(sdmcArchive, fsMakePath(PATH_ASCII, customAssetsOutPath.c_str()));
  // Open assets destination
  if (!R_SUCCEEDED(res = FSUSER_OpenFile(&customAssetsOut, sdmcArchive, fsMakePath(PATH_ASCII, customAssetsOutPath.c_str()), FS_OPEN_WRITE | FS_OPEN_CREATE, 0)))
  {
    return false;
  }

  if (auto file = FILEPtr{std::fopen(customAssetsInPath, "r"), std::fclose})
  {
    // obtain assets size
    fseek(file.get(), 0, SEEK_END);
    const auto lSize = static_cast<size_t>(ftell(file.get()));
    rewind(file.get());

    // copy assets into the buffer
    std::vector<char> buffer(lSize);
    fread(buffer.data(), 1, buffer.size(), file.get());

    // Write the assets to final destination
    if (!R_SUCCEEDED(res = FSFILE_Write(customAssetsOut, &bytesWritten, 0, buffer.data(), buffer.size(), FS_WRITE_FLUSH)))
    {
      return false;
    }
  }

  FSFILE_Close(customAssetsOut);

  /*-------------------
  |  TITLESCREEN LZS  |
  -------------------*/

  // Delete assets if it exists
  Handle titleassetsOut;
  const char* titleassetsInPath = "romfs:/zelda2_mag.gar.lzs";
  std::string titleassetsOutPath = lumaSdDir + "/romfs/actors/zelda2_mag.gar.lzs";
  FSUSER_DeleteFile(sdmcArchive, fsMakePath(PATH_ASCII, titleassetsOutPath.c_str()));
  // Open assets destination
  if (!R_SUCCEEDED(res = FSUSER_OpenFile(&titleassetsOut, sdmcArchive, fsMakePath(PATH_ASCII, titleassetsOutPath.c_str()), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
    return false;
  }

  if (auto file = FILEPtr{std::fopen(titleassetsInPath, "r"), std::fclose}) {
    // obtain assets size
    fseek(file.get(), 0, SEEK_END);
    const auto lSize = static_cast<size_t>(ftell(file.get()));
    rewind(file.get());

    // copy assets into the buffer
    std::vector<char> buffer(lSize);
    fread(buffer.data(), 1, buffer.size(), file.get());

    // Write the assets to final destination
    if (!R_SUCCEEDED(res = FSFILE_Write(titleassetsOut, &bytesWritten, 0, buffer.data(), buffer.size(), FS_WRITE_FLUSH))) {
      return false;
    }
  }

  FSFILE_Close(titleassetsOut);

   /*-------------------
  |  CUSTOM TUNIC LZS  |
  -------------------*/

  // Delete assets if it exists
  Handle tunicassetsOut;
  const char* tunicassetsInPath = "romfs:/zelda2_tunic_tint.gar.lzs";
  std::string tunicassetsOutPath = lumaSdDir + "/romfs/actors/zelda2_tunic_tint.gar.lzs";
  FSUSER_DeleteFile(sdmcArchive, fsMakePath(PATH_ASCII, tunicassetsOutPath.c_str()));
  // Open assets destination
  if (!R_SUCCEEDED(res = FSUSER_OpenFile(&tunicassetsOut, sdmcArchive, fsMakePath(PATH_ASCII, tunicassetsOutPath.c_str()), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
    return false;
  }

  if (auto file = FILEPtr{std::fopen(tunicassetsInPath, "r"), std::fclose}) {
    // obtain assets size
    fseek(file.get(), 0, SEEK_END);
    const auto lSize = static_cast<size_t>(ftell(file.get()));
    rewind(file.get());

    // copy assets into the buffer
    std::vector<char> buffer(lSize);
    fread(buffer.data(), 1, buffer.size(), file.get());

    // Write the assets to final destination
    if (!R_SUCCEEDED(res = FSFILE_Write(tunicassetsOut, &bytesWritten, 0, buffer.data(), buffer.size(), FS_WRITE_FLUSH))) {
      return false;
    }
  }

  FSFILE_Close(tunicassetsOut);

  /*-------------------
  |   CUSTOM MUSIC    |
  -------------------*/
  // code.ips is already written, so a failure here only costs the custom songs, never the patch
  CustomMusic::Place(sdmcArchive, lumaSdDir);

  /*-------------------
  | LOCALE EMULATION  |
  -------------------*/
  // Check if a language is selected, only the case if playing on console and region does not match selected game region
  if (Settings::LanguageSelect.Value<u8>() != Settings::LANGUAGE_NONE) {
    Handle localeOut;
    std::string localeOutPath = lumaSdDir + "/locale.txt";
    FSUSER_DeleteFile(sdmcArchive, fsMakePath(PATH_ASCII, localeOutPath.c_str()));

    if (!R_SUCCEEDED(res = FSUSER_OpenFile(&localeOut, sdmcArchive, fsMakePath(PATH_ASCII, localeOutPath.c_str()), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
      return false;
      }

    std::vector<char> buffer = { 'U', 'S', 'A', ' ', 'E', 'N' };
    // Change EN to appropriate language code if necessary
    switch (Settings::LanguageSelect.Value<u8>()) {
        case Settings::LANGUAGE_FRENCH:
            buffer[4] = 'F';
            buffer[5] = 'R';
            break;

        case Settings::LANGUAGE_SPANISH:
            buffer[4] = 'E';
            buffer[5] = 'S';
            break;

        case Settings::LANGUAGE_GERMAN:
            buffer[4] = 'D';
            buffer[5] = 'E';
            break;

        case Settings::LANGUAGE_ITALIAN:
            buffer[4] = 'I';
            buffer[5] = 'T';
    }

    //NA
    if (!Settings::RegionSelect){
      if (!R_SUCCEEDED(res = FSFILE_Write(localeOut, &bytesWritten, 0, buffer.data(), buffer.size(), FS_WRITE_FLUSH))) {
        return false;
        }
        FSFILE_Close(localeOut);
    }
    //EU
    if (Settings::RegionSelect){
      // Change USA to EUR
      buffer[0] = 'E';
      buffer[1] = 'U';
      buffer[2] = 'R';
      if (!R_SUCCEEDED(res = FSFILE_Write(localeOut, &bytesWritten, 0, buffer.data(), buffer.size(), FS_WRITE_FLUSH))) {
        return false;
        }
        FSFILE_Close(localeOut);
    }

  }

  FSUSER_CloseArchive(sdmcArchive);

  romfsExit();

  return true;
}
