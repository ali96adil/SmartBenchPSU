#include "smartbenchpsu/scpi_parser.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>

using namespace smartbenchpsu::scpi;
using smartbenchpsu::api::Decision;
using smartbenchpsu::api::RequestContext;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

int main() {
  smartbenchpsu::api::SessionGate gate;
  const RequestContext verified{true, true, true, true, true, 0};
  CHECK(gate.open(verified, 1, 1, 10));
  CHECK(authorize_line(gate, {1, 9, 1}, "OUTP ON", {}) ==
        Decision::DenyUnauthenticated);
  CHECK(authorize_line(gate, {1, 1, 1}, "OUTP?", verified) ==
        Decision::AllowReadOnly);
  CHECK(authorize_line(gate, {1, 2, 2}, "OUTP OFF", verified) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize_line(gate, {1, 1, 3}, "OUTP ON", verified) ==
        Decision::DenyReplay);
  CHECK(authorize_line(gate, {1, 2, 4}, "OUTP OFF", verified) ==
        Decision::DenyReplay);
  CHECK(authorize_line(gate, {1, 3, 10}, "OUTP ON", verified) ==
        Decision::DenyUnauthenticated);
  CHECK(authorize_command({ParseError::None, static_cast<Command>(255), 0},
                          verified) == Decision::DenyUnknownCommand);

  auto parsed = parse_line("*idn?\r\n");
  CHECK(parsed.error == ParseError::None && parsed.command == Command::Identify);
  parsed = parse_line("MEAS:VOLT?");
  CHECK(parsed.error == ParseError::None &&
        parsed.command == Command::QueryVoltage);
  parsed = parse_line("CURR 1.250");
  CHECK(parsed.error == ParseError::None &&
        parsed.command == Command::SetCurrent && parsed.value > 1.249F &&
        parsed.value < 1.251F);
  parsed = parse_line("VOLT -0.5");
  CHECK(parsed.error == ParseError::None &&
        parsed.command == Command::SetVoltage && parsed.value < 0.0F);
  parsed = parse_line("OUTP ON");
  CHECK(parsed.error == ParseError::None &&
        parsed.command == Command::OutputOn);
  parsed = parse_line("OUTP OFF");
  CHECK(parsed.error == ParseError::None &&
        parsed.command == Command::OutputOff);
  CHECK(parse_line("OUTP:RAW ON").error == ParseError::Unsupported);
  CHECK(parse_line("OUTP ON\r\n\r\n").error == ParseError::Invalid);

  CHECK(parse_line("VOLT 1e3").error == ParseError::Invalid);
  CHECK(parse_line("CURR .5").error == ParseError::Invalid);
  CHECK(parse_line("VOLT 1.1234567").error == ParseError::Invalid);
  CHECK(parse_line("VOLT 1000001").error == ParseError::Invalid);
  CHECK(parse_line("VOLT 1;OUTP ON").error == ParseError::Invalid);
  CHECK(parse_line("").error == ParseError::Empty);
  CHECK(parse_line(std::string(kMaxLineBytes + 1U, 'A')).error ==
        ParseError::TooLong);

  const RequestContext authorized{true, true, true, true, true, 32U};
  const RequestContext anonymous{};
  CHECK(authorize_command(parse_line("MEAS:VOLT?"), authorized) ==
        Decision::AllowReadOnly);
  CHECK(authorize_command(parse_line("VOLT 12.0"), authorized) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize_command(parse_line("OUTP ON"), anonymous) ==
        Decision::DenyUnauthenticated);
  CHECK(authorize_command(parse_line("OUTP OFF"), authorized) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize_command(parse_line("OUTP:RAW ON"), authorized) ==
        Decision::DenyUnknownCommand);

  smartbenchpsu::api::SessionGate service;
  using smartbenchpsu::readback::OutputReadback;
  smartbenchpsu::readback::Reading sample{12000, 265, 3160, OutputReadback::On, 100, true};
  CHECK(service.open(authorized, 5, 100, 200));
  auto ask = [&](std::uint64_t seq, std::string_view request, std::uint64_t now = 110) {
    return std::string(query(service, {5, seq, now}, request, authorized, sample, 10).line);
  };
  CHECK(ask(1, "*idn?").find("SmartBenchPSU,Development") == 0);
  CHECK(ask(2, "MEAS:VOLT?") == "12.000\n");
  CHECK(ask(2, "MEAS:CURR?").empty());
  CHECK(ask(3, "MEAS:CURR?") == "0.265\n");
  CHECK(ask(4, "OUTP?") == "1\n");
  CHECK(ask(5, "OUTP OFF") == "READ_ONLY\n");
  CHECK(ask(6, "SYST:STAT?") == "READBACK_VALID\n");
  CHECK(ask(7, "OUTP?") == "1\n");
  sample.output = OutputReadback::Unknown;
  CHECK(ask(8, "OUTP?") == "UNAVAILABLE\n");
  sample.output = OutputReadback::Off;
  CHECK(ask(9, "OUTP?") == "0\n");
  CHECK(ask(10, "MEAS:VOLT?", 111) == "UNAVAILABLE\n");
  CHECK(ask(11, "SYST:STAT?", 111) == "UNAVAILABLE\n");
  CHECK(ask(12, "MEAS:VOLT?;OUTP ON", 111).empty());
  CHECK(query(service, {5, 13, 111}, "*IDN?", anonymous, sample, 10).line[0] == 0);
  CHECK(ask(14, "*IDN?", 200).empty());

  // Deterministic arbitrary-byte corpus for bounded parsing and sanitizer CI.
  std::uint32_t random_state = 0xC0FFEEU;
  for (std::size_t sample = 0U; sample < 4096U; ++sample) {
    random_state = random_state * 1664525U + 1013904223U;
    const std::size_t length = random_state % (kMaxLineBytes + 12U);
    std::string bytes;
    bytes.reserve(length);
    for (std::size_t index = 0U; index < length; ++index) {
      random_state = random_state * 1664525U + 1013904223U;
      bytes.push_back(static_cast<char>((random_state >> 24U) & 0xFFU));
    }
    const auto fuzzed = parse_line(bytes);
    CHECK(static_cast<unsigned int>(fuzzed.error) <=
          static_cast<unsigned int>(ParseError::Unsupported));
    if (fuzzed.error == ParseError::None) {
      CHECK(static_cast<unsigned int>(fuzzed.command) <=
            static_cast<unsigned int>(Command::OutputOff));
      CHECK(std::isfinite(fuzzed.value));
    }
  }

  std::cout << "SCPI parser checks PASS" << std::endl;
  return 0;
}
