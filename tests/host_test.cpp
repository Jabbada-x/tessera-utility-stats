#include "../components/utility_stats/utility_stats.h"
#include <cassert>
#include <memory>
#include <iostream>
using namespace tessera;
using esphome::utility_stats::UtilityStats;

static void answer(UtilityStats &p, const char *json, uint32_t reply=serial) {
  JsonDocument msg, result;
  assert(!deserializeJson(result,json));
  msg["ok"]=true; msg["re"]=reply; msg["result"]=result;
  p.on_message(msg.as<JsonObjectConst>());
}
static std::unique_ptr<Tile> tile(UtilityStats &p, const char *key, int rows=3, const char *manual="", const char *name="", const char *threshold=nullptr) {
  JsonDocument config; config["source"]=key; config["statistic"]=manual;
  if (threshold) config["threshold"]=threshold;
  std::unique_ptr<Tile> t(p.make());
  t->create({nullptr,180,rows*55,2,static_cast<uint8_t>(rows),name,config.as<JsonObjectConst>()});
  return t;
}
static void expect_request(Tile &t, const char *name) {
  t.on_tick(clock_value);
  assert(request["ask"]==name);
}
int main(){
  setenv("TZ","Europe/Berlin",1); tzset();
  clock_value=1792972800; // Monday after the autumn clock change.
  UtilityStats p; p.setup();
  for (const auto &sample : {std::pair{"water","m³"}, {"solar","kWh"}, {"gas","ft³"}, {"home","Wh"}}) {
    objects.clear();
    auto t=tile(p,sample.first);
    expect_request(*t,"energy/get_prefs");
    std::string field=std::string(sample.first)=="home"?"stat_energy_to":"stat_energy_from";
    auto prefs=std::string("{\"energy_sources\":[{\"type\":\"")+sample.first+"\",\""+field+"\":\"sensor.meter\"}]}";
    answer(p,prefs.c_str());
    expect_request(*t,"recorder/get_statistics_metadata");
    assert(request["data"]["statistic_ids"][0]=="sensor.meter");
    auto meta=std::string("[{\"has_sum\":true,\"display_unit_of_measurement\":\"")+sample.second+"\"}]";
    answer(p,meta.c_str());
    expect_request(*t,"recorder/statistics_during_period");
    assert(request["data"]["period"]=="day" && request["data"]["types"][0]=="change");
    answer(p,R"({"sensor.meter":[{"start":1792879200000,"change":0},{"start":1792969200000,"change":0.42}]})");
    bool volume = std::string(sample.second) == "m³";
    std::string expected = volume ? "0.420 m³" : std::string(sample.first)=="gas" ? "0.012 m³" : std::string(sample.first)=="home" ? "0.00 kWh" : "0.42 kWh";
    assert(objects[1].text==expected);
    assert(objects[2].text==(expected.find("m³") != std::string::npos ? "yesterday 0.000 m³" : "yesterday 0.00 kWh"));
    assert(objects[4].hidden && !objects[10].hidden && objects[10].h==1);
    t->on_theme();
  }
  objects.clear();
  auto grid=tile(p,"import",2,"","Utility statistics","0,300");
  assert(objects[0].text=="import · today");
  expect_request(*grid,"energy/get_prefs");
  answer(p,R"({"energy_sources":[{"type":"grid","flow_from":[{"stat_energy_from":"sensor.old"}]}]})");
  expect_request(*grid,"recorder/get_statistics_metadata");
  assert(request["data"]["statistic_ids"][0]=="sensor.old" && objects.size()==17);
  answer(p,R"([{"has_sum":true,"display_unit_of_measurement":"kWh"}])");
  answer(p,R"({"sensor.old":[{"start":1792879200000,"change":0.300}]})");
  assert(objects[9].h > 1 && objects[9].tone == static_cast<int>(Tone::ALERT));
  grid->on_tap();
  assert(objects[2].text.find("-7 d") == 0);
  grid->on_tap();
  assert(objects[2].text == "yesterday 0.30 kWh");
  clock_value += 900;
  expect_request(*grid,"energy/get_prefs");
  auto previous=serial;
  auto other=tile(p,"gas",2,"custom:gas");
  expect_request(*other,"recorder/get_statistics_metadata");
  assert(request["data"]["statistic_ids"][0]=="custom:gas");
  grid.reset();
  answer(p,"[]",previous);
  assert(objects[19].text=="loading");
  answer(p,"[]");
  assert(objects[19].text=="error");
  objects.clear();
  auto ambiguous=tile(p,"solar");
  expect_request(*ambiguous,"energy/get_prefs");
  answer(p,R"({"energy_sources":[{"type":"solar","stat_energy_from":"sensor.a"},{"type":"solar","stat_energy_from":"sensor.b"}]})");
  for (auto id : {"sensor.a", "sensor.b"}) {
    assert(request["data"]["statistic_ids"][0]==id);
    answer(p,R"([{"has_sum":true,"display_unit_of_measurement":"Wh"}])");
    answer(p,R"({"meter":[{"start":1792969200000,"change":1250}]})");
  }
  assert(objects[1].text=="2.50 kWh");
  clock_value+=901;
  expect_request(*ambiguous,"energy/get_prefs");
  answer(p,R"({"energy_sources":[]})");
  assert(objects[2].text=="missing");
  std::cout<<"Host transport, units, missing days, layouts, retries and independent tiles passed\n";
}
