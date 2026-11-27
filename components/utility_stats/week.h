#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace esphome::utility_stats {
// Indices 0..6 are the seven completed local days. Index 7 is today.
struct Week {
  std::array<double, 8> days;
  Week() { days.fill(NAN); }
  void record(int relative_day, double change) {
    if (relative_day >= -7 && relative_day <= 0 && std::isfinite(change) && change >= 0)
      days[7 + relative_day] = change;
  }
  double peak() const {
    double value = 0;
    for (int i = 0; i < 7; ++i)
      if (std::isfinite(days[i])) value = std::max(value, days[i]);
    return value;
  }
};
}
