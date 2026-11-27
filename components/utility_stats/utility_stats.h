#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::utility_stats {
class DailyTile;
class UtilityStats : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void on_message(JsonObjectConst message) override;
  float get_setup_priority() const override { return setup_priority::DATA; }
 private:
  friend class DailyTile;
  DailyTile *tiles_ = nullptr;
};
}
