#include "utility_stats.h"
#include "week.h"
#include <cstdio>
#include <ctime>
#include <string>

namespace esphome::utility_stats {
using tessera::Font;
namespace ui = tessera::ui;

struct Source {
  const char *key, *type, *field;
};
static constexpr Source sources[] = {
    {"import","grid","stat_energy_from"}, {"export","grid","stat_energy_to"},
    {"home","home","stat_energy_to"}, {"solar","solar","stat_energy_from"},
    {"charge","battery","stat_energy_to"}, {"discharge","battery","stat_energy_from"},
    {"gas","gas","stat_energy_from"}, {"water","water","stat_energy_from"}};

class DailyTile : public tessera::Tile {
 public:
  explicit DailyTile(UtilityStats *owner) : owner_(owner) {
    next_ = owner_->tiles_;
    owner_->tiles_ = this;
  }
  ~DailyTile() override {
    auto link = &owner_->tiles_;
    while (*link && *link != this) link = &(*link)->next_;
    if (*link) *link = next_;
  }
  void create(const tessera::TileContext &c) override {
    std::string kind = c.options["source"] | "import";
    for (const auto &s : sources) if (kind == s.key) source_ = &s;
    manual_ = c.options["statistic"] | "";
    if (manual_.empty()) manual_ = c.options["meter"] | "";
    width_ = c.width;
    height_ = c.height;
    auto label = [&](Font face, auto role) {
      auto obj = ui::label(c.parent, face, role);
      lv_obj_set_width(obj, width_);
      return obj;
    };
    title_ = label(Font::BODY, theme::MUTED);
    value_ = label(Font::VALUE, theme::INK);
    note_ = label(Font::BODY, theme::MUTED);
    std::string title = c.name && *c.name ? c.name : owner_->text(source_->key);
    std::string dated = title + " · " + owner_->text("today");
    ui::set_text(title_, ui::text_width(dated, Font::BODY) <= width_ ? dated : title);
    const int line = ui::line_height(Font::BODY);
    chart_ = c.rows >= 3 && height_ >= 4 * line + ui::px(16);
    if (chart_) {
      caption_ = label(Font::BODY, theme::MUTED);
      ui::set_text(caption_, owner_->text("week"));
      for (auto &bar : bars_) bar = ui::block(c.parent, theme::ACCENT);
    }
    paint();
  }
  void on_tick(uint32_t epoch) override {
    if (!epoch) return;
    auto now = tessera::local_time(epoch);
    int date = now.year * 10000 + now.month * 100 + now.day;
    if (date != date_) {
      date_ = date;
      reset();
    }
    if (pending_ && epoch >= due_) fail("error", epoch);
    if (pending_ || epoch < due_) return;
    if (phase_ == Phase::idle) reset();
    JsonDocument req;
    if (phase_ == Phase::prefs) req["ask"] = "energy/get_prefs";
    else {
      auto data = req["data"].to<JsonObject>();
      data["statistic_ids"].to<JsonArray>().add(id_.c_str());
      if (phase_ == Phase::meta) req["ask"] = "recorder/get_statistics_metadata";
      else {
        req["ask"] = "recorder/statistics_during_period";
        data["period"] = "day";
        data["types"].to<JsonArray>().add("change");
        // Pad the UTC window. Calendar-day assignment below uses the screen's HA zone.
        time_t start = epoch - 9 * 86400;
        struct tm utc{};
        gmtime_r(&start, &utc);
        char stamp[24];
        strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &utc);
        data["start_time"] = stamp;
      }
    }
    pending_ = tessera::send(owner_, req.as<JsonObjectConst>());
    due_ = epoch + 30;
    if (!pending_) fail("error", epoch);
  }
  void receive(JsonObjectConst msg) {
    if (!pending_ || (msg["re"] | 0u) != pending_) return;
    pending_ = 0;
    due_ = 0;
    uint32_t now = tessera::epoch();
    if (!(msg["ok"] | false)) return fail("error", now);
    auto result = msg["result"];
    if (phase_ == Phase::prefs) {
      bool ambiguous = false;
      auto pick = [&](JsonVariantConst v) {
        const char *s = v.as<const char *>();
        if (!s || !*s) return;
        if (!id_.empty() && id_ != s) ambiguous = true;
        else id_ = s;
      };
      for (JsonObjectConst entry : result["energy_sources"].as<JsonArrayConst>()) {
        if (std::string(entry["type"] | "") != source_->type) continue;
        pick(entry[source_->field]);
        if (std::string(source_->type) == "grid") {
          const char *flows = std::string(source_->key) == "export" ? "flow_to" : "flow_from";
          for (JsonObjectConst flow : entry[flows].as<JsonArrayConst>()) pick(flow[source_->field]);
        }
      }
      if (ambiguous || id_.size() >= 48) return fail("many", now);
      if (id_.empty()) return fail("missing", now);
      phase_ = Phase::meta;
      on_tick(now);
    } else if (phase_ == Phase::meta) {
      auto meta = result[0];
      unit_ = meta["display_unit_of_measurement"] | "";
      if (!(meta["has_sum"] | false) || unit_.empty()) return fail("error", now);
      phase_ = Phase::stats;
      on_tick(now);
    } else {
      Week fresh;
      // This request contains exactly one ID. Tessera may shorten object keys.
      for (JsonPairConst pair : result.as<JsonObjectConst>())
        for (JsonObjectConst row : pair.value().as<JsonArrayConst>()) {
          if (!row["change"].is<double>()) continue;
          // Recorder returns epoch milliseconds. Bench fixtures use epoch seconds.
          double start = row["start"].as<double>();
          if (start >= 100000000000.0) start /= 1000.0;
          if (start > 0 && start <= UINT32_MAX)
            fresh.record(tessera::days_from_today(static_cast<uint32_t>(start)), row["change"].as<double>());
        }
      week_ = fresh;
      status_ = nullptr;
      phase_ = Phase::idle;
      due_ = now + 900;
      paint();
    }
  }
  void on_theme() override {
    ui::set_color(title_, theme::MUTED);
    ui::set_color(value_, theme::INK);
    ui::set_color(note_, theme::MUTED);
    if (caption_) ui::set_color(caption_, theme::MUTED);
    for (auto bar : bars_) if (bar) ui::set_fill(bar, tessera::Tone::NORMAL, theme::ACCENT);
  }
 private:
  friend class UtilityStats;
  enum class Phase { prefs, meta, stats, idle };
  void reset() {
    pending_ = due_ = 0;
    id_ = manual_;
    phase_ = id_.empty() ? Phase::prefs : Phase::meta;
    if (date_ != shown_date_) {
      week_ = Week{};
      status_ = "loading";
      shown_date_ = date_;
      paint();
    }
  }
  void fail(const char *reason, uint32_t now) {
    pending_ = 0;
    phase_ = Phase::idle;
    due_ = now + 120;
    week_ = Week{};
    status_ = reason;
    paint();
  }
  std::string amount(double v) const {
    if (!std::isfinite(v)) return "—";
    char number[32];
    snprintf(number, sizeof(number), unit_ == "m³" ? "%.3f" : "%.2f", v);
    return std::string(number) + " " + unit_.c_str();
  }
  void paint() {
    auto big = status_ ? std::string("—") : amount(week_.days[7]);
    auto face = Font::VALUE;
    int line = ui::line_height(Font::BODY);
    for (auto f : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY}) {
      face = f;
      if (ui::text_width(big, f) <= width_ && ui::line_height(f) + (chart_ ? 3 : 2) * line <= height_) break;
    }
    ui::set_font(value_, face);
    ui::set_text(value_, big);
    lv_obj_set_y(value_, line);
    int y = line + ui::line_height(face);
    ui::set_text(note_, status_ ? owner_->text(status_) : std::string(owner_->text("yesterday")) + " " + amount(week_.days[6]));
    lv_obj_set_y(note_, y);
    if (!chart_) return;
    y += line;
    lv_obj_set_y(caption_, y);
    int available = std::max(1, height_ - y - line);
    double peak = week_.peak();
    for (int i = 0; i < 7; ++i) {
      double v = week_.days[i];
      if (!std::isfinite(v)) { lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_HIDDEN); continue; }
      lv_obj_clear_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
      int h = peak > 0 ? std::max(1, int(v / peak * available)) : 1;
      lv_obj_set_size(bars_[i], std::max(1, width_ / 7 - ui::px(2)), h);
      lv_obj_set_pos(bars_[i], i * width_ / 7, height_ - h);
    }
  }
  UtilityStats *owner_;
  DailyTile *next_{};
  const Source *source_ = &sources[0];
  tessera::Text id_, manual_, unit_;
  Week week_;
  Phase phase_ = Phase::prefs;
  uint32_t pending_ = 0, due_ = 0;
  int date_ = 0, shown_date_ = 0, width_ = 0, height_ = 0;
  const char *status_ = "loading";
  bool chart_ = false;
  lv_obj_t *title_{}, *value_{}, *note_{}, *caption_{};
  std::array<lv_obj_t *, 7> bars_{};
};
void UtilityStats::setup() {
  add_tile("daily", [this]() { return new DailyTile(this); });
}
void UtilityStats::on_message(JsonObjectConst msg) {
  for (auto tile = tiles_; tile; tile = tile->next_) tile->receive(msg);
}
}
