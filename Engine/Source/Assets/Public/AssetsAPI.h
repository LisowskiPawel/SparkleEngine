// Marks the symbols the Assets module exports.

#pragma once

#ifdef SPARKLE_ASSETS_EXPORTS
  #define SPARKLE_ASSETS_API __declspec(dllexport)
#else
  #define SPARKLE_ASSETS_API __declspec(dllimport)
#endif
