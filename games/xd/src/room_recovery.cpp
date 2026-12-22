#include "xd_room_recovery.h"

#include "xd_added_rows.h"

#include <cstdint>
#include <cstdio>

extern "C" {
void floorLink(int32_t floor, int32_t pos);
void floorLinkWithSE(int32_t floor, int32_t pos, int32_t se);
void floorReturnSavePoint(void);
void* floorDataBiosGetPtr(uint32_t key);
uint32_t gamedatasaveGetStatus(void* save, uint32_t kind);
void gamedatasaveSetStatus(void* save, uint32_t kind, uint32_t value);
void* savedataGetStatus(void* save, int32_t kind);
}

namespace {
xd::roomrec::Place sLast{};
bool sRecovering = false;
xd::roomrec::Place sTarget{};

bool ModRoom(uint32_t floor) {
  for (const engine::mods::AddedRow& r : xd::added::Rows()) {
    if (r.table == "floordata" && r.id == floor) return true;
  }
  return false;
}
}

namespace xd::roomrec {
bool FloorExists(uint32_t floor) { return floor != 0 && floorDataBiosGetPtr(floor) != nullptr; }
bool EntranceOk(uint32_t floor, uint32_t entrance) {
  (void)entrance;
  return FloorExists(floor);
}
void NoteLink(uint32_t floor, uint32_t entrance) {
  if (floor == 0 || ModRoom(floor) || !FloorExists(floor)) return;
  if (sLast.floor == floor && sLast.entrance == entrance) return;
  sLast = {floor, entrance};
}
Place Last() { return sLast; }
void SetLast(Place p) { sLast = p; }
void StartRecovery(Place target) {
  sRecovering = true;
  sTarget = target;
}
bool Recovering() { return sRecovering; }
}

extern "C" {
void PortXD_ScriptFloorLink(int32_t floor, int32_t pos) {
  xd::roomrec::NoteLink(static_cast<uint32_t>(floor), static_cast<uint32_t>(pos));
  floorLink(floor, pos);
}
void PortXD_ScriptFloorLinkSE(int32_t floor, int32_t pos, int32_t se) {
  xd::roomrec::NoteLink(static_cast<uint32_t>(floor), static_cast<uint32_t>(pos));
  floorLinkWithSE(floor, pos, se);
}
void PortXD_ReturnSavePoint(void) {
  if (sRecovering) {
    sRecovering = false;
    const uint32_t was = gamedatasaveGetStatus(nullptr, 5), prev = gamedatasaveGetStatus(nullptr, 7), pos = gamedatasaveGetStatus(nullptr, 8);
    gamedatasaveSetStatus(nullptr, 5, sTarget.floor);
    gamedatasaveSetStatus(nullptr, 7, sTarget.floor);
    gamedatasaveSetStatus(nullptr, 8, sTarget.entrance);
    if (uint32_t* header = static_cast<uint32_t*>(savedataGetStatus(nullptr, 0x16))) header[1] = 0;
    std::fprintf(stderr, "[room recovery] RETURN TO SAFETY: the save's room %u (previous %u, entrance %u) is replaced in memory by room 0x%X, entrance %u; "
                         "nothing on the card changes until the player saves\n", was, prev, pos, sTarget.floor, sTarget.entrance);
    sLast = sTarget;
  }
  floorReturnSavePoint();
}
}
