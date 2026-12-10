#pragma once

#include <functional>
#include "../Arduino.h"

typedef int gpio_num_t;
extern std::function<int(uint64_t)> fakeLine;   
inline int gpio_get_level(gpio_num_t) { return fakeLine ? fakeLine(fakeMicros) : 1; }
