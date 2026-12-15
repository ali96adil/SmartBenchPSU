#include "smartbenchpsu/bench_monitor.hpp"

#include <algorithm>
#include <cmath>

namespace smartbenchpsu::runtime {
using hardware::FanRequest;
using readback::OutputReadback;

namespace {
bool configured(const MonitorConfig& c) {
  return c.address && c.address <= 247 && c.firmware_raw && c.timeout_ms &&
      c.timeout_ms <= c.max_age_ms && std::isfinite(c.fan_stop_c) &&
      std::isfinite(c.fan_start_c) && std::isfinite(c.trip_c) &&
      c.fan_stop_c < c.fan_start_c && c.fan_start_c < c.trip_c;
}
}  // namespace

dps5005::ReadResult acquire(const config::HardwareProfile& p, const MonitorConfig& c,
                            dps5005::ExchangeFunction exchange, void* context) {
  if (!config::can_read_dps_uart(p) || !configured(c)) return {};
  return dps5005::ReadStatusRegisters(c.address, c.timeout_ms, 1, exchange, context);
}

BenchMonitor::BenchMonitor(DeviceRuntime& runtime, const config::HardwareProfile& profile,
                           hardware::BoardServices& services, MonitorConfig c)
    : device_(runtime), board_(profile, services), config_(c),
      enabled_(configured(c) && config::can_read_dps_uart(profile) &&
               config::can_monitor_thermal(profile) && config::can_control_fan(profile)) {}

bool BenchMonitor::fan(FanRequest request) {
  if (fan_ == request) return true;
  if (board_.request_fan(request) != hardware::ServiceResult::Ok) {
    fan_ = FanRequest::NoChange;
    return false;
  }
  fan_ = request;
  return true;
}

bool BenchMonitor::reject(SafetyFault reason, std::uint64_t now) {
  current_ = {};
  device_.reject_sample(reason, now);
  if (enabled_) fan(FanRequest::Run);
  return false;
}

void BenchMonitor::poll(std::uint64_t now) {
  device_.poll(now);
  if (now < last_now_ || (current_.valid && !readback::fresh(current_, now, config_.max_age_ms)))
    reject(SafetyFault::StaleTelemetry, now);
  if (now > last_now_) last_now_ = now;
}

void BenchMonitor::service(ObservationSlot& slot, std::uint64_t now) {
  Observation sample{};
  switch (slot.take(sample)) {
    case ObservationSlot::Result::Empty: poll(now); break;
    case ObservationSlot::Result::Lost: reject(SafetyFault::StaleTelemetry, now); break;
    case ObservationSlot::Result::Sample: accept(sample, now); break;
  }
}

bool BenchMonitor::accept(const Observation& s, std::uint64_t now) {
  if (!enabled_ || !device_.snapshot().booted) return reject(SafetyFault::InvalidConfiguration, now);
  if (now < last_now_) return reject(SafetyFault::StaleTelemetry, now);
  poll(now);
  if (s.sensor != hardware::ServiceResult::Ok)
    return reject(SafetyFault::InvalidMeasurement, now);
  const auto oldest = std::min({s.started_ms, s.temperature.captured_at_ms, s.independent_ms});
  if ((seen_ && s.started_ms <= last_start_) || s.started_ms > now ||
      s.temperature.captured_at_ms > now || s.independent_ms > now ||
      (link_lost_ && oldest <= loss_ms_) || now - oldest > config_.max_age_ms)
    return reject(SafetyFault::StaleTelemetry, now);
  seen_ = true;
  last_start_ = s.started_ms;
  if (s.dps.status != dps5005::ReadStatus::kOk ||
      s.dps.decode_status != dps5005::DecodeStatus::kOk) {
    link_lost_ = true;
    loss_ms_ = now;
    device_.communication(false, now);
    return reject(SafetyFault::InvalidMeasurement, now);
  }
  const auto& t = s.dps.telemetry;
  const auto temp = s.temperature.celsius;
  if (t.address != config_.address || t.model_code != dps5005::kModelCode ||
      t.firmware_raw != config_.firmware_raw || !std::isfinite(temp) ||
      !std::isfinite(t.output_voltage_v) || t.output_voltage_v < 0 || t.output_voltage_v > 655.35 ||
      !std::isfinite(t.output_current_a) || t.output_current_a < 0 || t.output_current_a > 65.535 ||
      t.mode == dps5005::RegulationMode::kUnknown)
    return reject(SafetyFault::InvalidMeasurement, now);
  if (temp >= config_.trip_c) return reject(SafetyFault::OverTemperature, now);
  switch (t.protection) {
    case dps5005::Protection::kNormal: break;
    case dps5005::Protection::kOverVoltage: return reject(SafetyFault::OverVoltage, now);
    case dps5005::Protection::kOverCurrent: return reject(SafetyFault::OverCurrent, now);
    case dps5005::Protection::kOverPower: return reject(SafetyFault::OverPower, now);
    default: return reject(SafetyFault::InvalidMeasurement, now);
  }
  const auto output = t.output_enabled ? OutputReadback::On : OutputReadback::Off;
  if (!t.output_known || output != s.independent ||
      (t.output_enabled && !device_.snapshot().output_requested))
    return reject(SafetyFault::OutputMismatch, now);
  const bool cooling = device_.snapshot().state == SafetyState::FaultLatched || temp >= config_.fan_start_c || output == OutputReadback::On ||
      (temp > config_.fan_stop_c && fan_ != FanRequest::Stop);
  if (!fan(cooling ? FanRequest::Run : FanRequest::Stop))
    return reject(SafetyFault::CoolingFailed, now);
  if (link_lost_) device_.communication(true, oldest);
  link_lost_ = false;
  if (!device_.observe({static_cast<float>(t.output_voltage_v),
                        static_cast<float>(t.output_current_a), temp, oldest, ++sequence_}, now))
    return reject(SafetyFault::InvalidMeasurement, now);
  const auto mv = static_cast<std::uint32_t>(std::lround(t.output_voltage_v * 1000));
  const auto ma = static_cast<std::uint32_t>(std::lround(t.output_current_a * 1000));
  const auto mw = static_cast<std::uint32_t>((static_cast<std::uint64_t>(mv) * ma + 500) / 1000);
  current_ = {mv, ma, mw, output, oldest, true};
  return true;
}

readback::Reading BenchMonitor::reading(std::uint64_t now) const {
  const auto state = device_.snapshot();
  if (!state.booted || state.state == SafetyState::FaultLatched || now < last_now_ ||
      !readback::fresh(current_, now, config_.max_age_ms)) return {};
  return current_;
}
}  // namespace smartbenchpsu::runtime
