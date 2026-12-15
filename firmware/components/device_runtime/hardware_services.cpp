#include "smartbenchpsu/hardware_services.hpp"

namespace smartbenchpsu::hardware {
namespace {

template <typename T>
ServiceResult validate_output(T* output) {
  return output == nullptr ? ServiceResult::InvalidArgument
                           : ServiceResult::Unsupported;
}

bool valid(FanRequest request) {
  return request == FanRequest::Stop || request == FanRequest::Run;
}

bool valid(AtxPowerRequest request) {
  return request == AtxPowerRequest::Standby ||
         request == AtxPowerRequest::Run;
}

}  // namespace

ServiceResult UnavailableBoardServices::read_local_controls(
    LocalControls* controls) {
  return validate_output(controls);
}

ServiceResult UnavailableBoardServices::read_temperature(
    TemperatureReading* reading) {
  return validate_output(reading);
}

ServiceResult UnavailableBoardServices::request_fan(FanRequest request) {
  return valid(request) ? ServiceResult::Unsupported
                        : ServiceResult::InvalidArgument;
}

ServiceResult UnavailableBoardServices::request_atx_power(
    AtxPowerRequest request) {
  return valid(request) ? ServiceResult::Unsupported
                        : ServiceResult::InvalidArgument;
}

ServiceResult UnavailableBoardServices::read_standby(
    StandbyAvailability* availability) {
  return validate_output(availability);
}

GuardedBoardServices::GuardedBoardServices(
    const config::HardwareProfile& profile, BoardServices& services)
    : profile_(profile), services_(services) {}

ServiceResult GuardedBoardServices::read_local_controls(
    LocalControls* controls) {
  if (controls == nullptr) {
    return ServiceResult::InvalidArgument;
  }
  if (!config::can_read_local_controls(profile_)) {
    return ServiceResult::Unsupported;
  }
  return services_.read_local_controls(controls);
}

ServiceResult GuardedBoardServices::read_temperature(
    TemperatureReading* reading) {
  if (reading == nullptr) {
    return ServiceResult::InvalidArgument;
  }
  if (!config::can_monitor_thermal(profile_)) {
    return ServiceResult::Unsupported;
  }
  return services_.read_temperature(reading);
}

ServiceResult GuardedBoardServices::request_fan(FanRequest request) {
  if (!valid(request)) {
    return ServiceResult::InvalidArgument;
  }
  if (!config::can_control_fan(profile_)) {
    return ServiceResult::Unsupported;
  }
  return services_.request_fan(request);
}

ServiceResult GuardedBoardServices::request_atx_power(
    AtxPowerRequest request) {
  if (!valid(request)) {
    return ServiceResult::InvalidArgument;
  }
  if (!config::can_control_ps_on(profile_)) {
    return ServiceResult::Unsupported;
  }
  return services_.request_atx_power(request);
}

ServiceResult GuardedBoardServices::read_standby(
    StandbyAvailability* availability) {
  if (availability == nullptr) {
    return ServiceResult::InvalidArgument;
  }
  if (!config::can_control_ps_on(profile_)) {
    return ServiceResult::Unsupported;
  }
  return services_.read_standby(availability);
}

}  // namespace smartbenchpsu::hardware
