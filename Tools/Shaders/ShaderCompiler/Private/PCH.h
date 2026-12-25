// The cook tool's precompiled header: widely used headers that rarely change.

#pragma once

#define NOMINMAX
#ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
#endif

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>
#include <string>
#include <functional>
