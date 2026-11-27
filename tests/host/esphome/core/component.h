#pragma once
namespace esphome {
namespace setup_priority { constexpr float DATA = 0; }
struct Component { virtual void setup() = 0; virtual float get_setup_priority() const = 0; };
}
