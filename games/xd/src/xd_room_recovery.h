#pragma once
#include <cstdint>

namespace xd::roomrec {
struct Place {
  uint32_t floor = 0, entrance = 0;
};
bool FloorExists(uint32_t floor);
bool EntranceOk(uint32_t floor, uint32_t entrance);
void NoteLink(uint32_t floor, uint32_t entrance);
Place Last();
void SetLast(Place p);
void StartRecovery(Place target);
bool Recovering();
}
