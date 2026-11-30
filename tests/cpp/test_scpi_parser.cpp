#include "smartbenchpsu/scpi_parser.hpp"

#include <iostream>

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

  std::cout << "SCPI parser checks PASS" << std::endl;
  return 0;
}
