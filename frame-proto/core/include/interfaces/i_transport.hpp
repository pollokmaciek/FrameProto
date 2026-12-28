/**
 * @file i_transport.hpp
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

enum class TransportError : std::uint8_t {
  Ok = 0,
  WouldBlock,
  Disconnected,
  InvalidArg,
  IoError,
};

struct TransportResult {
  TransportError error{TransportError::Ok};
  std::size_t bytes{0};
};

class ITransport {
public:
  virtual ~ITransport() = default;

  virtual TransportResult send(std::span<const std::uint8_t> bytes) = 0;

  virtual TransportResult recv(std::span<std::uint8_t> dst) = 0;

protected:
  ITransport() = default;
  ITransport(const ITransport &) = default;
  ITransport &operator=(const ITransport &) = default;
  ITransport(ITransport &&) = default;
  ITransport &operator=(ITransport &&) = default;
};

} /* namespace mp */