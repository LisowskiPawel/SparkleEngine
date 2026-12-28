// Marks what the editor module exports to the products that host it.

#pragma once

#ifdef SPARKLE_EDITOR_EXPORTS
  #define SPARKLE_EDITOR_API __declspec(dllexport)
#else
  #define SPARKLE_EDITOR_API __declspec(dllimport)
#endif
