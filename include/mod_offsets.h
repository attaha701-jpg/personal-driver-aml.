#pragma once
#include <cstdint>

namespace Offsets {

// Fill these ONLY with verified GTA SA Android 2.00 (armeabi-v7a) RVAs / struct offsets.
// Leaving them at 0 keeps the plugin safe (no invalid dereferences or crashes).
inline constexpr uintptr_t kVehicleProcessControlRva = 0x0;
inline constexpr uintptr_t kDriverPedOffset = 0x0;

} // namespace Offsets
