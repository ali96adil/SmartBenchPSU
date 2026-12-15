#include "smartbenchpsu/scpi_parser.hpp"

#include <array>
#include <cstdio>

namespace smartbenchpsu::scpi {
namespace {

bool parse_decimal(std::string_view text, float& value) {
  if (text.empty() || text.size() > 32U) return false;
  std::size_t index = 0U;
  bool negative = false;
  if (text[index] == '+' || text[index] == '-') {
    negative = text[index] == '-';
    ++index;
  }
  if (index == text.size()) return false;

  double whole = 0.0;
  std::size_t whole_digits = 0U;
  while (index < text.size() && text[index] >= '0' && text[index] <= '9') {
    whole = whole * 10.0 + static_cast<double>(text[index] - '0');
    if (whole > 1000000.0) return false;
    ++whole_digits;
    ++index;
  }
  if (whole_digits == 0U) return false;

  double fraction = 0.0;
  double place = 0.1;
  if (index < text.size() && text[index] == '.') {
    ++index;
    std::size_t fraction_digits = 0U;
    while (index < text.size() && text[index] >= '0' && text[index] <= '9') {
      if (fraction_digits >= 6U) return false;
      fraction += static_cast<double>(text[index] - '0') * place;
      place *= 0.1;
      ++fraction_digits;
      ++index;
    }
    if (fraction_digits == 0U) return false;
  }
  if (index != text.size()) return false;
  const double parsed = whole + fraction;
  value = static_cast<float>(negative ? -parsed : parsed);
  return true;
}

}  // namespace

ParseResult parse_line(std::string_view line) {
  if (line.size() > kMaxLineBytes) return {ParseError::TooLong};
  if (!line.empty() && line.back() == '\n') line.remove_suffix(1U);
  if (!line.empty() && line.back() == '\r') line.remove_suffix(1U);
  while (!line.empty() && line.front() == ' ') line.remove_prefix(1U);
  while (!line.empty() && line.back() == ' ') line.remove_suffix(1U);
  if (line.empty()) return {ParseError::Empty};

  std::array<char, kMaxLineBytes + 1U> normalized{};
  for (std::size_t i = 0U; i < line.size(); ++i) {
    const unsigned char ch = static_cast<unsigned char>(line[i]);
    if (ch < 0x20U || ch > 0x7eU) return {ParseError::Invalid};
    normalized[i] = (ch >= 'a' && ch <= 'z')
                        ? static_cast<char>(ch - 'a' + 'A')
                        : static_cast<char>(ch);
  }
  const std::string_view text(normalized.data(), line.size());
  if (text == "*IDN?") return {ParseError::None, Command::Identify, 0.0F};
  if (text == "MEAS:VOLT?") return {ParseError::None, Command::QueryVoltage, 0.0F};
  if (text == "MEAS:CURR?") return {ParseError::None, Command::QueryCurrent, 0.0F};
  if (text == "OUTP?") return {ParseError::None, Command::QueryOutput, 0.0F};
  if (text == "SYST:STAT?") return {ParseError::None, Command::QueryStatus, 0.0F};
  if (text == "OUTP ON") return {ParseError::None, Command::OutputOn, 0.0F};
  if (text == "OUTP OFF") return {ParseError::None, Command::OutputOff, 0.0F};

  if (text.size() > 5U && text.substr(0U, 5U) == "VOLT ") {
    float value = 0.0F;
    if (parse_decimal(text.substr(5U), value))
      return {ParseError::None, Command::SetVoltage, value};
    return {ParseError::Invalid};
  }
  if (text.size() > 5U && text.substr(0U, 5U) == "CURR ") {
    float value = 0.0F;
    if (parse_decimal(text.substr(5U), value))
      return {ParseError::None, Command::SetCurrent, value};
    return {ParseError::Invalid};
  }
  return {ParseError::Unsupported};
}


api::Decision authorize_command(const ParseResult& parsed,
                                const api::RequestContext& context) {
  if (parsed.error != ParseError::None) {
    return api::Decision::DenyUnknownCommand;
  }
  api::Command command = api::Command::ReadTelemetry;
  switch (parsed.command) {
    case Command::Identify:
    case Command::QueryVoltage:
    case Command::QueryCurrent:
    case Command::QueryOutput:
    case Command::QueryStatus:
      command = api::Command::ReadTelemetry;
      break;
    case Command::SetVoltage:
    case Command::SetCurrent:
      command = api::Command::ChangeSetpoints;
      break;
    case Command::OutputOn:
      command = api::Command::EnableOutput;
      break;
    case Command::OutputOff:
      command = api::Command::DisableOutput;
      break;
    default:
      return api::Decision::DenyUnknownCommand;
  }
  return api::authorize(context, command);
}

api::Decision authorize_line(api::SessionGate& session, api::RequestStamp stamp,
                             std::string_view line, api::RequestContext context) {
  context.body_bytes = line.size();
  return session.check(authorize_command(parse_line(line), context), stamp);
}

Reply query(api::SessionGate& session, api::RequestStamp stamp,
            std::string_view line, api::RequestContext context,
            const readback::Reading& reading, std::uint64_t max_age_ms) {
  const auto parsed = parse_line(line);
  context.body_bytes = line.size();
  const auto decision = session.check(authorize_command(parsed, context), stamp);
  if (decision == api::Decision::RouteThroughDeviceRuntime) return {"READ_ONLY\n"};
  if (decision != api::Decision::AllowReadOnly) return {};
  if (parsed.command == Command::Identify) return {"SmartBenchPSU,Development,UNKNOWN,1\n"};
  const bool available = readback::fresh(reading, stamp.now_ms, max_age_ms);
  if (parsed.command == Command::QueryStatus)
    return available ? Reply{"READBACK_VALID\n"} : Reply{"UNAVAILABLE\n"};
  if (!available) return {"UNAVAILABLE\n"};
  if (parsed.command == Command::QueryOutput)
    return reading.output == readback::OutputReadback::On ? Reply{"1\n"} : Reply{"0\n"};
  if (parsed.command != Command::QueryVoltage && parsed.command != Command::QueryCurrent)
    return {};
  const auto milli = parsed.command == Command::QueryVoltage
      ? reading.millivolts : reading.milliamps;
  Reply result{};
  const int n = std::snprintf(result.line, sizeof(result.line), "%lu.%03lu\n",
                              static_cast<unsigned long>(milli / 1000),
                              static_cast<unsigned long>(milli % 1000));
  if (n <= 0 || static_cast<std::size_t>(n) >= sizeof(result.line)) return {};
  return result;
}

}  // namespace smartbenchpsu::scpi
