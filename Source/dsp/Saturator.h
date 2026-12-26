// Saturacion tanh. drive es ganancia lineal (>= 1) antes de la curva.
#pragma once

#include <cmath>

namespace texturr
{
inline float saturate (float x, float drive) { return std::tanh (drive * x); }
}
