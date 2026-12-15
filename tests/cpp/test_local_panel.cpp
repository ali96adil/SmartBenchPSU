#include "smartbenchpsu/power_sequence.hpp"
#include "smartbenchpsu/setpoint_encoder.hpp"
#include "smartbenchpsu/local_panel.hpp"

#include <cassert>
#include <cstdlib>
#include <iostream>

using namespace smartbenchpsu;
using namespace smartbenchpsu::hardware;
using namespace smartbenchpsu::runtime;

struct Fake final : BoardServices {
  LocalControls keys{};
  ServiceResult result{ServiceResult::Ok};
  unsigned reads{};
  ServiceResult read_local_controls(LocalControls* out) override {
    ++reads;
    *out = keys;
    return result;
  }
  ServiceResult read_temperature(TemperatureReading*) override { std::abort(); }
  ServiceResult request_atx_power(AtxPowerRequest) override { std::abort(); }
  ServiceResult request_fan(FanRequest) override { std::abort(); }
  ServiceResult read_standby(StandbyAvailability*) override { std::abort(); }
};

config::HardwareProfile synthetic() {
  config::HardwareProfile p{};
  p.qualification = config::ProfileQualification::PhysicallyQualified;
  p.profile_id[0] = 'T';
  p.board_revision[0] = 'R';
  p.qualification_record[0] = 'D';
  p.capabilities.physical_output_control = p.capabilities.local_controls = true;
  p.isolation_verified = p.independent_cutoff_verified = p.independent_ovp_verified = true;
  p.output_control_path_verified = p.local_controls_verified = true;
  return p;
}

struct Fixture {
  Fake fake;
  GuardedBoardServices board{synthetic(), fake};
  DeviceRuntime device{config::DeviceConfig{1, {5, 2, 10, 65, 100}}, synthetic()};
  LocalPanel panel{device, board};
  std::uint64_t now{0}, seq{0};
  Fixture() {
    assert(device.boot({true,true,true}) == BootResult::StartedReady);
    assert(device.setpoints(2, 0.5F));
  }
  PanelEvent tick(unsigned mask, unsigned dt = 10, bool measure = true) {
    now += dt;
    if (measure) assert(device.observe({2, 0.5F, 30, now, ++seq}, now));
    fake.keys = {bool(mask & 1), bool(mask & 2), bool(mask & 4), now};
    return panel.poll(now);
  }
  void release() { tick(0); tick(0, 30); }
  PanelEvent hold(unsigned mask, bool measure = true) {
    tick(mask);
    for (int i = 0; i < 7; ++i) tick(mask, 100, measure);
    tick(mask, 99, measure);
    assert(!device.snapshot().output_requested);
    return tick(mask, 1, measure);
  }
};

int main() {
  using Input = PowerSequence::Input;
  using Phase = PowerSequence::State;
  auto profile = synthetic();
  profile.capabilities.ps_on_control = true;
  profile.ps_on_polarity_verified = profile.ps_on_reset_inactive_verified = true;
  SupplyFeedback cold{1,true,true,false,false,true};
  PowerSequence locked(profile,false,10,50);
  locked.step(Input::LocalReset,cold,1);
  assert(locked.state()==Phase::Locked);
  for (int i=0;i<8;++i) {
    PowerSequence power(profile,true,10,50);
    auto feedback = cold;
    auto step = [&](Input command, unsigned now) {
      feedback.captured_ms = now;
      return power.step(command,feedback,now);
    };
    assert(!step(Input::Start,1).atx_run);
    assert(!step(Input::LocalReset,2).atx_run);
    assert(step(Input::Start,3).atx_run);
    if (i==0) step(Input::Observe,53);
    else if (i==1) { feedback.boost_good=true; step(Input::Observe,4); }
    else {
      feedback.atx_good=true;
      const auto boost=step(Input::Observe,4);
      assert(boost.boost_run && !boost.permit_output);
      feedback.boost_good=true;
      assert(step(Input::Observe,5).permit_output);
      if (i==2) feedback.interlock_closed=false;
      if (i==3) feedback.atx_good=false;
      if (i==4) feedback.boost_good=false;
      if (i==5) feedback.valid=false;
      const auto off=power.step(i==6 ? Input::Emergency : Input::Observe,feedback,i==7 ? 16 : 6);
      assert(!off.permit_output && !off.atx_run && !off.boost_run);
    }
    assert(power.state()==Phase::Tripped);
    feedback=cold;
    assert(!step(Input::Start,60).atx_run && power.state()==Phase::Tripped);
    assert(!step(Input::LocalReset,61).atx_run && power.state()==Phase::Standby);
    assert(!step(Input::Observe,62).atx_run);
  }
  Fixture safety;
  PowerSequence supervisor(profile,true,10,50);
  safety.tick(0);
  supervisor.supervise(safety.device,Input::LocalReset,{10,true,true,false,false,true},10);
  supervisor.supervise(safety.device,Input::Start,{11,true,true,false,false,true},11);
  supervisor.supervise(safety.device,Input::Observe,{12,true,true,true,false,true},12);
  assert(supervisor.supervise(safety.device,Input::Observe,{13,true,true,true,true,true},13).permit_output);
  assert(!safety.device.snapshot().output_requested);
  assert(safety.device.request_timed_enable(14,100));
  assert(!supervisor.supervise(safety.device,Input::Emergency,{15,true,true,true,true,false},15).atx_run);
  assert(!safety.device.snapshot().output_requested);
  assert(safety.device.snapshot().state==SafetyState::FaultLatched);
  assert(!safety.device.request_timed_enable(16,100));
  Fixture edit;
  SetpointEncoder dial(edit.device);
  using Axis = SetpointEncoder::Axis;
  using Result = SetpointEncoder::Result;
  std::uint64_t clock = 0;
  auto rotate = [&](Axis axis, std::initializer_list<unsigned> sequence) {
    auto result = Result::Idle;
    for (auto ab : sequence) result = dial.sample(ab, axis, ++clock);
    return result;
  };
  assert(rotate(Axis::Voltage,{0,1,0,1,3,2,0}) == Result::Applied);
  assert(edit.device.requested_setpoints().voltage_v == 2.01F);
  assert(rotate(Axis::Current,{0,2,3,1,0}) == Result::Applied);
  assert(edit.device.requested_setpoints().current_a == 0.499F);
  assert(rotate(Axis::Voltage,{0,3,2,0}) == Result::Reset);
  assert(edit.device.setpoints(5,1));
  assert(rotate(Axis::Voltage,{1,3,2,0}) == Result::Rejected);
  assert(edit.device.requested_setpoints().voltage_v == 5);
  Fixture timed;
  timed.tick(0);
  auto& runtime = timed.device;
  assert(!runtime.request_timed_enable(10,0));
  assert(!runtime.request_timed_enable(10,14400001));
  assert(!runtime.request_timed_enable(UINT64_MAX,1));
  assert(runtime.request_timed_enable(10,50));
  assert(!runtime.request_timed_enable(11,500));
  runtime.poll(59);
  assert(runtime.snapshot().output_requested);
  runtime.poll(60);
  assert(!runtime.snapshot().output_requested);
  assert(runtime.request_timed_enable(61,20));
  runtime.poll(60);
  assert(!runtime.snapshot().output_requested);
  assert(runtime.request_timed_enable(62,50));
  runtime.interlock(false,63);
  assert(!runtime.snapshot().output_requested);
  assert(!runtime.request_timed_enable(64,50));
  using E = PanelEvent;
  Fixture f;
  assert(f.hold(1) == E::None);  // Held at boot.
  f.tick(0);
  f.tick(0, 29);
  assert(f.hold(1) == E::None);
  f.release();
  f.tick(1);
  assert(f.tick(0) == E::ShortEnableIgnored);
  assert(f.hold(1) == E::None);  // Bounce during release.
  f.release();
  assert(f.hold(1) == E::EnableAccepted);
  assert(f.device.snapshot().output_requested);
  assert(f.tick(3) == E::DisableRequested);
  assert(!f.device.snapshot().output_requested);
  assert(f.hold(1) == E::None);
  f.release();
  assert(f.hold(1) == E::EnableAccepted);
  f.release();
  assert(f.hold(4) == E::StandbyRequested);
  assert(!f.device.snapshot().output_requested);
  assert(f.tick(4) == E::DisableRequested);
  f.release();
  assert(f.tick(5) == E::DisableRequested);
  assert(f.hold(1) == E::None);
  f.release();
  assert(f.hold(1, false) == E::EnableRejected);  // Stale measurement.
  assert(f.hold(1) == E::None);

  for (unsigned reason = 0; reason < 6; ++reason) {
    Fixture t;
    t.release();
    assert(t.hold(1) == E::EnableAccepted);
    auto at = t.now;
    auto now = at + 1;
    switch (reason) {
      case 0: t.fake.result = ServiceResult::Failed; break;
      case 1: ++at; ++at; break;  // Future.
      case 2: break;  // Duplicate.
      case 3: --at; break;
      case 4: now = at + 101; at = now; break;
      case 5: now = at - 1; break;
    }
    t.fake.keys.captured_at_ms = at;
    assert(t.panel.poll(now) == E::InputLost);
    assert(!t.device.snapshot().output_requested);
    t.fake.result = ServiceResult::Ok;
    t.now += 110;
    assert(t.hold(1) == E::None);
  }

  // Buffered samples cannot shorten the hold as seen by the owner.
  Fixture delayed;
  delayed.release();
  delayed.fake.keys = {true, false, false, 50};
  assert(delayed.panel.poll(140) == E::None);
  for (unsigned i = 1; i <= 8; ++i) {
    delayed.fake.keys.captured_at_ms = 50 + 100*i;
    assert(delayed.panel.poll(140 + 90*i) == E::None);
  }
  assert(!delayed.device.snapshot().output_requested);

  Fixture blocked;
  GuardedBoardServices unavailable({}, blocked.fake);
  LocalPanel no_board(blocked.device, unavailable);
  assert(no_board.poll(10) == E::InputLost && !blocked.fake.reads);
  Fixture trip;
  trip.release();
  trip.tick(1);
  trip.device.interlock(false, trip.now);
  assert(trip.tick(1, 10, false) == E::EnableRejected);
  trip.tick(2, 10, false);
  assert(trip.device.snapshot().state == SafetyState::FaultLatched);
  std::cout << "Local panel policy passed with synthetic inputs\n";
}
