#pragma once
#include "week.h"
#include <ArduinoJson.h>
#include <string>
#include <vector>

namespace esphome::utility_stats {
struct Meter {
  std::string id;
  int sign;
};
struct MeterPlan {
  std::vector<Meter> meters;
  bool valid = true;

  void add(const char *id, int sign) {
    if (!id || !*id) return;
    // Tessera bounds strings in an unmapped HA response. Never query a cut ID.
    if (std::string(id).size() >= 48) { valid = false; return; }
    for (const auto &meter : meters) {
      if (meter.id == id) {
        if (meter.sign != sign) valid = false;
        return;
      }
    }
    meters.push_back({id, sign});
  }

  void discover(JsonArrayConst sources, const std::string &kind) {
    bool balance = kind == "home";
    if (balance) {
      for (JsonObjectConst e : sources)
        if (std::string(e["type"] | "") == "home") add(e["stat_energy_to"], 1);
      if (!meters.empty() || !valid) return;
    }
    for (JsonObjectConst e : sources) {
      std::string type = e["type"] | "";
      auto flow = [&](const char *field, const char *legacy, int sign) {
        add(e[field], sign);
        for (JsonObjectConst f : e[legacy].as<JsonArrayConst>()) add(f[field], sign);
      };
      if (type == "grid") {
        if (balance || kind == "import") flow("stat_energy_from","flow_from",1);
        if (balance || kind == "export") flow("stat_energy_to","flow_to",balance ? -1 : 1);
      } else if (type == "battery") {
        auto battery = [&](const char *total, const char *a, const char *b, int sign) {
          if (e[total].is<const char *>()) add(e[total],sign);
          else { add(e[a],sign); add(e[b],sign); }
        };
        if (balance || kind == "charge") battery("stat_energy_to","stat_energy_from_grid","stat_energy_from_solar",balance ? -1 : 1);
        if (balance || kind == "discharge") battery("stat_energy_from","stat_energy_to_home","stat_energy_to_grid",1);
      } else if (kind == type || (balance && type == "solar")) {
        add(e["stat_energy_from"],1);
      }
    }
  }
};

// All electric flows use kWh. Volume meters share m³; gas measured in energy
// can only be combined with other energy meters.
inline double scale_for(const std::string &unit, bool electric, std::string &out) {
  out = "kWh";
  if (unit == "Wh") return 0.001;
  if (unit == "kWh") return 1;
  if (unit == "MWh") return 1000;
  if (unit == "GWh") return 1e6;
  if (unit == "MJ") return 1.0 / 3.6;
  if (electric) return NAN;
  out = "m³";
  if (unit == "m³" || unit == "m3") return 1;
  if (unit == "L" || unit == "l") return 0.001;
  if (unit == "ft³") return 0.028316846592;
  out = unit;
  return unit.empty() ? NAN : 1;
}
}
