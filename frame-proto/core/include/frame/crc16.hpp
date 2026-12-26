/**
 * @file crc16.hpp
 */
#pragma once

#include <cstdint>
#include <array>
#include <cstddef>
#include <span>

namespace mp {

inline constexpr std::uint16_t kCrc16Init = 0xFFFFU;

namespace detail {

inline constexpr std::uint16_t kCrc16Poly = 0x1021U;

constexpr std::array<std::uint16_t, 256> make_crc16_table() {
  std::array<std::uint16_t, 256> table{};

  for (std::size_t i = 0; i < table.size(); i++) {

    auto crc = static_cast<std::uint16_t>(i << 8);
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc & 0x8000U) != 0U) {
        crc = static_cast<std::uint16_t>((crc << 1U) ^ kCrc16Poly);
      } else {
        crc = static_cast<std::uint16_t>(crc << 1U);
      }
    }
    table[i] = crc;
  }
  return table;
}

inline constexpr auto kCrc16Table = make_crc16_table();

} /* namespace detail */

constexpr std::uint16_t crc16_ccitt_update(std::uint16_t crc,
                                           std::uint8_t byte) {
  const auto idx = static_cast<std::uint8_t>((crc >> 8) ^ byte);
  return static_cast<std::uint16_t>((crc << 8U) ^ detail::kCrc16Table[idx]);
}

constexpr std::uint16_t crc16_ccitt(std::span<const std::uint8_t> data,
                                    std::uint16_t init = kCrc16Init) {
  std::uint16_t crc = init;
  for (const std::uint8_t byte : data) {
    crc = crc16_ccitt_update(crc, byte);
  }
  return crc;
}

} /* namespace mp */