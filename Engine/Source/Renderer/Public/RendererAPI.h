// Marks which renderer symbols other modules may link against.

#pragma once

#ifdef SPARKLE_RENDERER_EXPORTS
  #define SPARKLE_RENDERER_API __declspec(dllexport)
#else
  #define SPARKLE_RENDERER_API __declspec(dllimport)
#endif
