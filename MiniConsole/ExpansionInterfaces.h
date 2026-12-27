#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Expansion {

#if defined(MINICONSOLE_P7_INTERFACES)
#if !defined(MINICONSOLE_TFT114) || !defined(MINICONSOLE_BREAKOUT_P3)
#error "The P7 peripheral pinout requires the TFT breakout build."
#endif

struct ProgramStoragePins {
  static constexpr uint8_t Clock = 14;
  static constexpr uint8_t ControllerOut = 15;
  static constexpr uint8_t ControllerIn = 16;
  static constexpr uint8_t Select = 38;
  static constexpr uint8_t OtherSelect = 17;
};

struct InfraredPins {
  static constexpr uint8_t Transmit = 39;
  static constexpr uint8_t Receive = 40;
  static constexpr uint32_t CarrierHz = 38000;
};
#endif

// This contract exposes catalog data only. Program contents and any execution
// format belong in a future design.
struct ProgramEntry {
  char id[24];
  char title[32];
  uint16_t requiredApi;
};

enum class CatalogResult : uint8_t { Ready, Unavailable, Invalid };

class ProgramCatalog {
public:
  virtual ~ProgramCatalog() = default;
  virtual CatalogResult refresh() = 0;
  virtual size_t count() const = 0;
  virtual bool entry(size_t index, ProgramEntry &result) const = 0;
};

struct InfraredPulse {
  uint16_t microseconds;
  bool mark;
};

class InfraredPort {
public:
  virtual ~InfraredPort() = default;
  virtual bool transmit(const InfraredPulse *pulses, size_t count) = 0;
  virtual size_t receive(InfraredPulse *pulses, size_t capacity) = 0;
};

} // namespace Expansion
