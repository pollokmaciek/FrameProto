/**
 * @file i_transport.hpp
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

enum class ITransError : std::uint8_t {
    Ok = 0,
};

class ITransport {
public:
  virtual ~ITransport() = default;

  virtual ITransError send(std::span<const std::uint8_t> bytes) = 0;

  virtual std::size_t recv(std::span<std::uint8_t> dst) = 0;
};

} /* namespace mp */