// Includes the D3DX12 helpers without the warnings they raise in clang.

#pragma once

#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wswitch"
#endif

#include <d3dx12.h>

#if defined(__clang__)
  #pragma clang diagnostic pop
#endif
