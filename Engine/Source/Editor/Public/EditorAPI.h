// Declares the SparkleEditor DLL export macro.

#pragma once

#ifdef SPARKLE_EDITOR_EXPORTS
#define SPARKLE_EDITOR_API __declspec(dllexport)
#else
#define SPARKLE_EDITOR_API __declspec(dllimport)
#endif
