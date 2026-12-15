#include "smartbenchpsu/hardware_services.hpp"

#include <iostream>

using namespace smartbenchpsu;
using namespace smartbenchpsu::hardware;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

class MockBoardServices final : public BoardServices {
 public:
  ServiceResult read_local_controls(LocalControls* controls) override {
    ++calls;
    *controls = {false, true, false, 100U};
    return ServiceResult::Ok;
  }
  ServiceResult read_temperature(TemperatureReading* reading) override {
    ++calls;
    *reading = {42.0F, 101U};
    return ServiceResult::Ok;
  }
  ServiceResult request_fan(FanRequest request) override {
    ++calls;
    last_fan = request;
    return ServiceResult::Ok;
  }
  ServiceResult request_atx_power(AtxPowerRequest request) override {
    ++calls;
    last_power = request;
    return ServiceResult::Ok;
  }
  ServiceResult read_standby(StandbyAvailability* availability) override {
    ++calls;
    *availability = StandbyAvailability::Available;
    return ServiceResult::Ok;
  }

  int calls{0};
  FanRequest last_fan{FanRequest::NoChange};
  AtxPowerRequest last_power{AtxPowerRequest::NoChange};
};

config::HardwareProfile QualifiedFixture() {
  config::HardwareProfile profile{};
  profile.qualification = config::ProfileQualification::PhysicallyQualified;
  profile.profile_id[0] = 'T';
  profile.board_revision[0] = 'R';
  profile.qualification_record[0] = 'Q';
  profile.capabilities.local_controls = true;
  profile.capabilities.thermal_monitoring = true;
  profile.capabilities.fan_control = true;
  profile.capabilities.ps_on_control = true;
  profile.isolation_verified = true;
  profile.ps_on_polarity_verified = true;
  profile.ps_on_reset_inactive_verified = true;
  profile.fan_control_path_verified = true;
  profile.local_controls_verified = true;
  profile.thermal_sensor_verified = true;
  return profile;
}

}  // namespace

int main() {
  UnavailableBoardServices unavailable;
  LocalControls controls{};
  TemperatureReading temperature{};
  StandbyAvailability standby{StandbyAvailability::Unknown};
  CHECK(unavailable.read_local_controls(&controls) ==
        ServiceResult::Unsupported);
  CHECK(unavailable.read_temperature(&temperature) ==
        ServiceResult::Unsupported);
  CHECK(unavailable.request_fan(FanRequest::Run) == ServiceResult::Unsupported);
  CHECK(unavailable.request_atx_power(AtxPowerRequest::Run) ==
        ServiceResult::Unsupported);
  CHECK(unavailable.read_standby(&standby) == ServiceResult::Unsupported);
  CHECK(unavailable.read_local_controls(nullptr) ==
        ServiceResult::InvalidArgument);

  MockBoardServices mock;
  GuardedBoardServices unconfigured(config::HardwareProfile{}, mock);
  CHECK(unconfigured.read_local_controls(&controls) ==
        ServiceResult::Unsupported);
  CHECK(unconfigured.read_temperature(&temperature) ==
        ServiceResult::Unsupported);
  CHECK(unconfigured.request_fan(FanRequest::Run) ==
        ServiceResult::Unsupported);
  CHECK(unconfigured.request_atx_power(AtxPowerRequest::Run) ==
        ServiceResult::Unsupported);
  CHECK(unconfigured.read_standby(&standby) == ServiceResult::Unsupported);
  CHECK(mock.calls == 0);

  auto profile = QualifiedFixture();
  GuardedBoardServices guarded(profile, mock);
  CHECK(guarded.read_local_controls(&controls) == ServiceResult::Ok);
  CHECK(controls.disable_pressed);
  CHECK(guarded.read_temperature(&temperature) == ServiceResult::Ok);
  CHECK(temperature.celsius == 42.0F);
  CHECK(guarded.request_fan(FanRequest::Run) == ServiceResult::Ok);
  CHECK(mock.last_fan == FanRequest::Run);
  CHECK(guarded.request_atx_power(AtxPowerRequest::Standby) ==
        ServiceResult::Ok);
  CHECK(mock.last_power == AtxPowerRequest::Standby);
  CHECK(guarded.read_standby(&standby) == ServiceResult::Ok);
  CHECK(standby == StandbyAvailability::Available);
  CHECK(mock.calls == 5);
  CHECK(guarded.request_fan(FanRequest::NoChange) ==
        ServiceResult::InvalidArgument);

  auto unqualified = profile;
  unqualified.qualification = config::ProfileQualification::Unqualified;
  GuardedBoardServices invalid_profile(unqualified, mock);
  CHECK(invalid_profile.request_atx_power(AtxPowerRequest::Run) ==
        ServiceResult::Unsupported);
  CHECK(mock.calls == 5);

  auto missing_reset_proof = profile;
  missing_reset_proof.ps_on_reset_inactive_verified = false;
  GuardedBoardServices unproven_ps_on(missing_reset_proof, mock);
  CHECK(unproven_ps_on.request_atx_power(AtxPowerRequest::Run) ==
        ServiceResult::Unsupported);
  auto missing_fan_proof = profile;
  missing_fan_proof.fan_control_path_verified = false;
  GuardedBoardServices unproven_fan(missing_fan_proof, mock);
  CHECK(unproven_fan.request_fan(FanRequest::Run) ==
        ServiceResult::Unsupported);
  CHECK(mock.calls == 5);

  std::cout << "Hardware service gates PASS" << std::endl;
  return 0;
}
