// Symbol visibility of the application libraries.

#pragma once

#ifdef SPARKLE_APPLICATION_EXPORTS
  #define SPARKLE_APPLICATION_API __declspec(dllexport)
#else
  #define SPARKLE_APPLICATION_API __declspec(dllimport)
#endif

#ifdef SPARKLE_APPLICATION_EDITOR_EXPORTS
  #define SPARKLE_APPLICATION_EDITOR_API __declspec(dllexport)
#else
  #define SPARKLE_APPLICATION_EDITOR_API __declspec(dllimport)
#endif
