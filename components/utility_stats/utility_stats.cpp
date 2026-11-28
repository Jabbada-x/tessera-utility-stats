#include "utility_stats.h"
#include "meters.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>

namespace esphome::utility_stats {
using tessera::Font;
namespace ui = tessera::ui;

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
    kind_ = c.options["source"] | "import";
    count_ = std::clamp(c.options["days"] | 7, 2, 7);
    curve_ = std::string(c.options["style"] | "bars") == "line";
    show_numbers_ = c.options["numbers"] | true;
    threshold_ = read_threshold(c.options["threshold"]);
    std::string color = c.options["color"] | "accent";
    if (color == "green") tone_ = tessera::Tone::GOOD;
    if (color == "amber") tone_ = tessera::Tone::BUSY;
    manual_ = c.options["statistic"] | "";
    if (manual_.empty()) manual_ = c.options["meter"] | "";
    parent_ = c.parent;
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
    std::string title = c.name ? c.name : "";
    // Tessera can store the translated default tile name in older layouts.
    if (title.empty() || title == "Utility statistics" || title == "Verbrauchsstatistik")
      title = owner_->text(kind_.c_str());
    std::string dated = title + " · " + owner_->text("today");
    ui::set_text(title_, ui::text_width(dated, Font::BODY) <= width_ ? dated : title);
    const int line = ui::line_height(Font::BODY);
    chart_ = height_ >= 3 * line + ui::px(16) && width_ / count_ >= ui::px(5);
    if (chart_) {
      if (c.rows >= 3 && height_ >= 4 * line + ui::px(16))
        caption_ = label(Font::BODY, theme::MUTED);
      for (int i = 1; curve_ && i < count_; ++i) {
        segments_[i] = lv_line_create(c.parent);
        lv_obj_clear_flag(segments_[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_line_width(segments_[i], ui::px(2), 0);
      }
      for (int i = 0; i < count_; ++i) {
        bars_[i] = ui::block(c.parent, theme::ACCENT);
        lv_obj_set_style_pad_all(bars_[i], 0, 0);
      }
      if (show_numbers_)
        for (int i = 0; i < count_; ++i) labels_[i] = label(Font::BODY, theme::INK);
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
      data["statistic_ids"].to<JsonArray>().add(plan_.meters[index_].id.c_str());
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
      plan_.discover(result["energy_sources"].as<JsonArrayConst>(), kind_.c_str());
      if (!plan_.valid) return fail("many", now);
      if (plan_.meters.empty()) return fail("missing", now);
      phase_ = Phase::meta;
      on_tick(now);
    } else if (phase_ == Phase::meta) {
      auto meta = result[0];
      std::string output;
      scale_ = scale_for(meta["display_unit_of_measurement"] | "", kind_ != "gas" && kind_ != "water", output);
      if (!(meta["has_sum"] | false) || !std::isfinite(scale_)) return fail("error", now);
      if (index_ == 0) next_unit_ = output.c_str();
      else if (next_unit_ != output.c_str()) return fail("units", now);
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
      for (size_t i = 0; i < fresh.days.size(); ++i)
        combined_.days[i] += fresh.days[i] * scale_ * plan_.meters[index_].sign;
      if (++index_ < plan_.meters.size()) {
        phase_ = Phase::meta;
        on_tick(now);
        return;
      }
      week_ = combined_;
      unit_ = next_unit_;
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
    paint();
  }
  void on_tap() override {
    if (!chart_ || status_) return;
    int x = tessera::tap_point().x;
    int day = x >= 0 ? std::min(count_ - 1, x / (width_ / count_)) : (selected_ + 1) % count_;
    selected_ = day == selected_ ? -1 : day;
    paint();
  }
 private:
  friend class UtilityStats;
  enum class Phase { prefs, meta, stats, idle };
  static double read_threshold(JsonVariantConst option) {
    double value = option | 0.0;
    if (const char *entry = option.as<const char *>()) {
      std::string text(entry);
      auto start = text.find_first_not_of(" \t\r\n");
      if (start == std::string::npos) return 0;
      text = text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
      std::replace(text.begin(), text.end(), ',', '.');
      if (text.find_first_not_of("0123456789.") != std::string::npos) return 0;
      char *end = nullptr;
      value = std::strtod(text.c_str(), &end);
      if (*end != '\0') return 0;
    }
    return std::isfinite(value) && value > 0 && value <= 100000 ? value : 0;
  }
  void reset() {
    pending_ = due_ = 0;
    plan_ = MeterPlan{};
    if (!manual_.empty()) plan_.meters.push_back({manual_.c_str(), 1});
    index_ = 0;
    combined_.days.fill(0);
    phase_ = plan_.meters.empty() ? Phase::prefs : Phase::meta;
    if (date_ != shown_date_) {
      week_ = Week{};
      status_ = "loading";
      shown_date_ = date_;
      selected_ = -1;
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
    const int text_rows = caption_ ? 3 : 2;
    const int chart_space = chart_ ? ui::px(16) : 0;
    for (auto f : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY}) {
      face = f;
      if (ui::text_width(big, f) <= width_ && ui::line_height(f) + text_rows * line + chart_space <= height_) break;
    }
    ui::set_font(value_, face);
    ui::set_text(value_, big);
    lv_obj_set_y(value_, line);
    int y = line + ui::line_height(face);
    std::string note = status_ ? owner_->text(status_) : std::string(owner_->text("yesterday")) + " " + amount(week_.days[6]);
    std::string detail;
    if (selected_ >= 0) {
      int ago = count_ - selected_;
      detail = "-" + std::to_string(ago) + " d · " + amount(week_.days[7 - ago]);
    }
    ui::set_text(note_, !caption_ && !detail.empty() ? detail : note);
    lv_obj_set_y(note_, y);
    if (!chart_) return;
    int top = y + line;
    if (caption_) {
      lv_obj_set_y(caption_, top);
      ui::set_text(caption_, detail.empty() ? std::to_string(count_) + " " + owner_->text("days_label") : detail);
      top += line;
    }
    int cell = width_ / count_;
    bool numbers_fit = show_numbers_ && height_ - top > line + ui::px(8);
    std::array<std::string,7> numbers;
    double peak = 0;
    for (int i = 0; i < count_; ++i) {
      double v = week_.days[7 - count_ + i];
      if (!std::isfinite(v)) continue;
      peak = std::max(peak, v);
      numbers[i] = amount(v);
      numbers[i].resize(numbers[i].find(' '));
      while (numbers[i].find('.') != std::string::npos && numbers[i].back() == '0') numbers[i].pop_back();
      if (numbers[i].back() == '.') numbers[i].pop_back();
      if (ui::text_width(numbers[i], Font::BODY) > cell - ui::px(2)) numbers_fit = false;
    }
    int available = std::max(1, height_ - top - (numbers_fit ? line : 0) - ui::px(3));
    int last_x = 0, last_y = 0;
    for (int i = 0; i < count_; ++i) {
      double v = week_.days[7 - count_ + i];
      bool present = std::isfinite(v);
      auto visible = [](lv_obj_t *o, bool yes) {
        if (yes) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
      };
      visible(bars_[i], present);
      if (labels_[i]) visible(labels_[i], present && numbers_fit);
      bool connect = present && i > 0 && !numbers[i-1].empty();
      if (segments_[i]) visible(segments_[i], connect);
      if (!present) continue;
      int h = peak > 0 ? std::max(1, int(std::max(0.0,v) / peak * available)) : 1;
      int x = i * cell + cell/2;
      int py = height_ - ui::px(3) - h;
      // Decimal values parsed by Recorder and the editor can round differently.
      bool highlighted = threshold_ > 0 && v >= threshold_ * (1.0 - 2e-7);
      auto tone = highlighted ? tessera::Tone::ALERT : tone_;
      ui::set_fill(bars_[i], tone, theme::ACCENT);
      int point = std::max(2,ui::px(4));
      lv_obj_set_size(bars_[i], curve_ ? point : std::max(1,cell-ui::px(2)), curve_ ? point : h);
      lv_obj_set_pos(bars_[i], curve_ ? x-point/2 : i*cell, curve_ ? py-point/2 : py);
      if (curve_ && connect) {
        int y0 = std::min(last_y,py);
        auto &pair = points_[i];
        pair[0].x=0; pair[0].y=last_y-y0;
        pair[1].x=x-last_x; pair[1].y=py-y0;
        lv_line_set_points(segments_[i], pair.data(), 2);
        lv_obj_set_style_line_color(segments_[i], ui::tone_color(tone_, theme::ACCENT), 0);
        lv_obj_set_pos(segments_[i],last_x,y0);
      }
      if (numbers_fit) {
        ui::set_text(labels_[i], numbers[i]);
        bool inside = !curve_ && h >= line + ui::px(3);
        auto ink = theme::INK;
        if (inside) {
          auto luminance = [](lv_color_t color) {
            auto linear = [](uint8_t channel) {
              double value = channel / 255.0;
              return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * linear(color.red) + 0.7152 * linear(color.green) + 0.0722 * linear(color.blue);
          };
          const double fill = luminance(lv_obj_get_style_bg_color(bars_[i], LV_PART_MAIN));
          double best_contrast = 0;
          for (auto role : {theme::INK, theme::CARD, theme::ON_ACCENT}) {
            double text = luminance(ui::color(role));
            double contrast = (std::max(text, fill) + 0.05) / (std::min(text, fill) + 0.05);
            if (contrast > best_contrast) {
              best_contrast = contrast;
              ink = role;
            }
          }
        }
        ui::set_color(labels_[i], ink);
        auto container = inside ? bars_[i] : parent_;
        if (lv_obj_get_parent(labels_[i]) != container)
          lv_obj_set_parent(labels_[i], container);
        lv_obj_set_width(labels_[i], inside ? std::max(1, cell-ui::px(2)) : cell);
        lv_obj_set_pos(labels_[i], inside ? 0 : i*cell,
                       inside ? ui::px(1) : py-line-(curve_ ? point/2 : 0));
        lv_obj_set_style_text_align(labels_[i], LV_TEXT_ALIGN_CENTER,0);
      }
      last_x=x; last_y=py;
    }
  }
  UtilityStats *owner_;
  DailyTile *next_{};
  tessera::Text kind_, manual_, unit_, next_unit_;
  MeterPlan plan_;
  size_t index_ = 0;
  double scale_ = 1, threshold_ = 0;
  Week combined_;
  int count_ = 7, selected_ = -1;
  bool curve_ = false, show_numbers_ = true;
  tessera::Tone tone_ = tessera::Tone::NORMAL;
  std::array<lv_obj_t *, 7> labels_{}, segments_{};
  std::array<std::array<lv_point_precise_t, 2>, 7> points_{};
  Week week_;
  Phase phase_ = Phase::prefs;
  uint32_t pending_ = 0, due_ = 0;
  int date_ = 0, shown_date_ = 0, width_ = 0, height_ = 0;
  const char *status_ = "loading";
  bool chart_ = false;
  lv_obj_t *parent_{}, *title_{}, *value_{}, *note_{}, *caption_{};
  std::array<lv_obj_t *, 7> bars_{};
};
void UtilityStats::setup() {
  add_tile("daily", [this]() { return new DailyTile(this); });
}
void UtilityStats::on_message(JsonObjectConst msg) {
  for (auto tile = tiles_; tile; tile = tile->next_) tile->receive(msg);
}
}
