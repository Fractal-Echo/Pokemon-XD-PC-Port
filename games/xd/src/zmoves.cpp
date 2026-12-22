#include "xd_zmoves.h"
#include "xd_forms.h"
#include "xd_xg.h"
#include <map>
#include <set>
#include <vector>
#include "online_battle.h"

#include "../../../engine/mods/json.h"

namespace xd::z {
namespace {
struct Action {
  uint16_t species, item, target;
  uint32_t limit;
};
std::vector<Action> actions;
std::map<uint32_t, forms::Form> targets;
std::map<std::string, uint32_t> limits;
}

void ResetActions() {
  actions.clear();
  targets.clear();
  limits.clear();
}
const forms::Form* CustomForm(uint32_t row) {
  auto it = targets.find(row);
  return it == targets.end() ? nullptr : &it->second;
}
uint32_t Limit(uint16_t species, uint16_t item) {
  for (const auto& a : actions)
    if (a.species == species && a.item == item) return a.limit;
  return 1;
}

bool LoadActions(const std::string& text, const Resolver& resolve, std::string& error) {
  using namespace engine::mods::json;
  Value root;
  Reader reader(text);
  if (!reader.Document(root)) { error = reader.Error(); return false; }
  if (root.kind != Value::Kind::Array || root.items.empty()) { error = "expected an array of actions"; return false; }
  auto next = actions;
  auto formsByRow = targets;
  auto names = limits;
  for (const auto& entry : root.items) {
    const auto& fields = entry.fields;
    auto fail = [&](const char* why) { error = "line " + std::to_string(entry.line) + ": " + why; return false; };
    auto name = [&](const char* key) {
      auto i = fields.find(key);
      return i != fields.end() && i->second.kind == Value::Kind::String ? i->second.text : std::string();
    };
    auto id = [&](const char* key, const char* category) -> uint16_t {
      int64_t n = 0;
      const auto s = name(key);
      return !s.empty() && resolve(category, s, n) && n > 0 && n <= 65535 ? static_cast<uint16_t>(n) : 0;
    };
    Action a{};
    a.species = id("species", "species");
    a.item = id("item", "item");
    if (!a.species || !a.item) return fail("unknown species or held item");
    if (name("kind") != "form") return fail("kind must be form");
    a.target = id("result", "species");
    const auto group = name("limit");
    if (!a.target || group.empty() || fields.size() != 5) return fail("expected a result species and a named limit");
    if (!names.count(group)) {
      if (names.size() >= 31) return fail("too many separate form limits");
      names[group] = 2u << names.size();
    }
    a.limit = names.at(group);
    std::set<uint16_t> reachable{a.target};
    for (size_t old = 0; old < reachable.size();) {
      old = reachable.size();
      for (const auto& b : next) if (reachable.count(b.species)) reachable.insert(b.target);
    }
    if (reachable.count(a.species)) return fail("battle form cycle");
    auto& form = formsByRow[a.target];
    const auto base = forms::BaseOf(a.species);
    if (form.row && form.base != base) return fail("conflicting form origins");
    form.row = a.target;
    form.base = base;
    form.key = name("result");
    form.kind = forms::Kind::Battle;
    for (const auto& b : next)
      if (a.item == b.item && a.species == b.species) return fail("conflicting battle choices");
    next.push_back(a);
  }
  actions.swap(next);
  targets.swap(formsByRow);
  limits.swap(names);
  return true;
}

bool Enabled() { return !actions.empty() && !xg::On() && !online::Active(); }
uint16_t Burst(uint16_t species, uint16_t item) {
  if (!item || !Enabled()) return 0;
  for (const auto& a : actions)
    if (a.species == species && a.item == item) return a.target;
  return 0;
}
}
