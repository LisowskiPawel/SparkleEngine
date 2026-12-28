// Numeric constants shared by every shader.

#pragma once

static const float PI = 3.14159265358979323846f;
static const float TWO_PI = 6.28318530717958647692f;
static const float INV_PI = 0.31830988618379067154f;
static const float INV_TWO_PI = 0.15915494309189533577f;

// Peak luminous efficacy in lumen per watt. Scene data is photometric; dividing by it gives the radiometric quantity shaders use.
static const float LUMINOUS_EFFICACY = 683.0f;

static const float FLT_MAX = 3.402823466e+38f;
