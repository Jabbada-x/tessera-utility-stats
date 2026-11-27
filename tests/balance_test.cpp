#include "../components/utility_stats/utility_stats.h"
#include <cassert>
#include <fstream>
#include <memory>
#include <iostream>
using namespace tessera;
using esphome::utility_stats::UtilityStats;

// Replay real-shaped Recorder messages through the complete tile state machine.
int main(int argc, char **argv) {
  assert(argc == 2);
  setenv("TZ", "Europe/Berlin", 1);
  tzset();
  JsonDocument fixture;
  std::ifstream input(argv[1]);
  assert(!deserializeJson(fixture, input));
  clock_value = fixture["now"];
  UtilityStats owner;
  owner.setup();
  for (JsonPairConst example : fixture["expected"].as<JsonObjectConst>()) {
    objects.clear();
    JsonDocument options;
    options["source"] = example.key().c_str();
    options["style"] = "line";
    options["days"] = 3;
    options["threshold"] = 1;
    std::unique_ptr<Tile> tile(owner.make());
    tile->create({nullptr, 320, 210, 3, 3, "", options.as<JsonObjectConst>()});
    tile->on_tick(clock_value);
    for (int n = 0; n < 100 && objects[2].text == "loading"; ++n) {
      JsonDocument reply;
      reply["ok"] = true;
      reply["re"] = serial;
      auto id = request["data"]["statistic_ids"][0].as<const char*>();
      if (request["ask"] == "energy/get_prefs") reply["result"] = fixture["prefs"];
      else if (request["ask"] == "recorder/get_statistics_metadata")
        reply["result"].to<JsonArray>().add(fixture["meters"][id]["statistics_metadata"]);
      else reply["result"][id] = fixture["meters"][id]["statistics"];
      owner.on_message(reply.as<JsonObjectConst>());
    }
    assert(objects[1].text == example.value().as<std::string>());
    tile->on_tap();
    assert(objects[3].text.find("-3 d") == 0);
    tile->on_theme();
  }
  std::cout << "Daily meter totals and chart day selection passed\n";
}
