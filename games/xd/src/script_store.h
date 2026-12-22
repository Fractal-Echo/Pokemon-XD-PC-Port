#pragma once
#include <script_host.h>
#include <functional>
#include <string>
#include <vector>

namespace xd::scriptstore {

bool RenameTeams(const std::string& mod, uint32_t trainer, const std::u16string& before, const std::u16string& after,
                 const std::function<bool()>& save);
void RegisterSaveExt();
void RegisterApis(engine::script::Host& host);
void Describe(void* record, engine::script::Value& v);
bool FindInBoxes(void* pokemon, int& box, int& place);

std::vector<std::string> ModsInExtensionFile(const std::vector<uint8_t>& ext);

}
