#pragma once

#include "../c/astra_c_ffi.h"
#include <cstdint>
#include <span>
#include <string_view>

namespace astra::interop {

inline AstraFFISlice toFFISlice(std::string_view sv) noexcept {
    return AstraFFISlice{
        reinterpret_cast<const uint8_t*>(sv.data()),
        static_cast<uint64_t>(sv.size()),
    };
}

inline std::span<const uint8_t> fromFFISlice(AstraFFISlice slice) noexcept {
    return std::span<const uint8_t>(slice.data, static_cast<size_t>(slice.len));
}

}  // namespace astra::interop
