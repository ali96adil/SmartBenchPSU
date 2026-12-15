#include "smartbenchpsu/bench_monitor.hpp"
#include "smartbenchpsu/mqtt_policy.hpp"
#include "smartbenchpsu/scpi_parser.hpp"
#include <cassert>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

using namespace smartbenchpsu;
using namespace smartbenchpsu::hardware;
using namespace smartbenchpsu::runtime;
using readback::OutputReadback;
using namespace dps5005;
using namespace std::string_view_literals;

// All numbers and profile evidence below are synthetic.
constexpr MonitorConfig settings{1, 17, 50, 100, 30, 40, 60};
config::HardwareProfile fixture() {
  config::HardwareProfile p{};
  p.qualification = config::ProfileQualification::PhysicallyQualified;
  p.profile_id[0] = 'T';
  p.board_revision[0] = 'R';
  p.qualification_record[0] = 'Q';
  p.capabilities.dps_uart_read_only = p.capabilities.fan_control = true;
  p.capabilities.thermal_monitoring = p.capabilities.physical_output_control = true;
  p.independent_cutoff_verified = p.independent_ovp_verified = true;
  p.output_control_path_verified = p.isolation_verified = true;
  p.dps_readonly_protocol_verified = p.dps_uart_electrical_verified = true;
  p.fan_control_path_verified = p.thermal_sensor_verified = true;
  return p;
}
struct Fake final : BoardServices {
  FanRequest fan{};
  unsigned calls{}, reads{};
  bool fan_failed{}, corrupt{};
  std::uint16_t protection{}, output{};
  ServiceResult request_fan(FanRequest r) override {
    ++calls;
    fan = r;
    return fan_failed ? ServiceResult::Failed : ServiceResult::Ok;
  }
  ServiceResult read_local_controls(LocalControls*) override { std::abort(); }
  ServiceResult read_temperature(TemperatureReading*) override { std::abort(); }
  ServiceResult request_atx_power(AtxPowerRequest) override { std::abort(); }
  ServiceResult read_standby(StandbyAvailability*) override { std::abort(); }
};
ExchangeStatus exchange(void* ctx, const std::uint8_t* request, std::size_t n,
                        std::uint8_t* data, std::size_t capacity, std::size_t* length,
                        std::uint32_t timeout) {
  auto& f = *static_cast<Fake*>(ctx);
  ++f.reads;
  assert(n == 8 && request[0] == 1 && request[1] == 3 && request[5] == 13);
  assert(capacity >= 31 && timeout == 50);
  data[0] = 1; data[1] = 3; data[2] = 26;
  std::uint16_t words[]{1200,500,1200,265,0,2400,0,f.protection,0,f.output,0,5005,17};
  for (unsigned i = 0; i < 13; ++i) {
    data[3+2*i] = words[i] >> 8;
    data[4+2*i] = words[i] & 255;
  }
  auto crc = Crc16Modbus(data,29);
  data[29] = (crc & 255) ^ f.corrupt; data[30] = crc >> 8;
  *length = 31;
  return ExchangeStatus::kOk;
}

struct Test {
  Fake f;
  DeviceRuntime device{config::DeviceConfig{1,{15,2,30,60,100}}, fixture()};
  BenchMonitor monitor{device, fixture(), f, settings};
  Test() {
    assert(device.boot({true,true,true}) == BootResult::StartedReady);
    assert(device.setpoints(12,0.5F));
  }
  Observation sample(std::uint64_t now, float temp = 25) {
    return {acquire(fixture(),settings,exchange,&f),now,ServiceResult::Ok,{temp,now},
            f.output ? OutputReadback::On : OutputReadback::Off,now};
  }
};

int main() {
  ObservationSlot slot;
  Test lost;
  assert(slot.submit(lost.sample(1)));
  lost.monitor.service(slot, 1);
  assert(lost.device.request_enable(1));
  assert(slot.submit(lost.sample(10)));
  assert(!slot.submit(lost.sample(20)));
  lost.monitor.service(slot, 20);
  assert(!lost.device.snapshot().output_requested);
  assert(lost.device.snapshot().fault == SafetyFault::StaleTelemetry);
  assert(!lost.monitor.reading(20).valid);
  Test silent;
  assert(slot.submit(silent.sample(100)));
  silent.monitor.service(slot, 100);
  assert(silent.device.request_enable(100));
  silent.monitor.service(slot, 201);
  assert(!silent.device.snapshot().output_requested);
  std::atomic<bool> done{false};
  std::thread producer([&] {
    for (unsigned i = 1; i <= 100000; ++i) {
      Observation sample{};
      sample.started_ms = i;
      sample.temperature.captured_at_ms = i;
      slot.submit(sample);
    }
    done.store(true);
  });
  std::uint64_t last = 0;
  while (!done.load()) {
    Observation out{};
    if (slot.take(out) == ObservationSlot::Result::Sample) {
      assert(out.started_ms > last && out.temperature.captured_at_ms == out.started_ms);
      last = out.started_ms;
    }
  }
  producer.join();
  Test t;
  assert(acquire({},settings,exchange,&t.f).status == ReadStatus::kInvalidArgument);
  assert(acquire(fixture(),{},exchange,&t.f).status == ReadStatus::kInvalidArgument);
  assert(!t.f.reads);
  auto initial = t.sample(1);
  initial.dps.telemetry.output_voltage_v = 0;
  initial.dps.telemetry.output_current_a = 0;
  assert(t.monitor.accept(initial,1) && t.f.fan == FanRequest::Stop);
  assert(t.device.request_enable(1));
  t.f.output = 1;
  assert(t.monitor.accept(t.sample(20),20) && t.f.fan == FanRequest::Run);
  auto r = t.monitor.reading(20);
  assert(r.valid && r.millivolts == 12000 && r.milliamps == 265 && r.milliwatts == 3180);
  mqtt::Publication msg{};
  assert(mqtt::prepare_publication(mqtt::Entity::Power,"bench",r,20,100,msg));
  assert(msg.payload == "3.180"sv);
  api::SessionGate gate;
  api::RequestContext verified{true,true,true,true,true,0};
  assert(gate.open(verified,1,1,500));
  assert(scpi::query(gate,{1,1,20},"MEAS:CURR?",verified,r,100).line == "0.265\n"sv);
  t.monitor.poll(121);
  assert(t.device.snapshot().fault == SafetyFault::StaleTelemetry);
  assert(!t.device.snapshot().output_requested);
  r = t.monitor.reading(121);
  assert(!r.valid && !mqtt::prepare_publication(mqtt::Entity::Power,"bench",r,121,100,msg));
  assert(scpi::query(gate,{1,2,121},"OUTP?",verified,r,100).line == "UNAVAILABLE\n"sv);

  Test reconnect;
  reconnect.f.corrupt = true;
  assert(!reconnect.monitor.accept(reconnect.sample(10),20));
  reconnect.f.corrupt = false;
  auto queued = reconnect.sample(21);
  queued.independent_ms = 20;
  assert(!reconnect.monitor.accept(queued,21));
  assert(!reconnect.device.acknowledge_fault(21));
  assert(reconnect.monitor.accept(reconnect.sample(22),22));
  assert(reconnect.device.acknowledge_fault(22) && !reconnect.device.snapshot().output_requested);

  Test fan;
  for (auto pair : {std::pair<int,float>{1,25},{2,40},{3,35},{4,30}}) {
    assert(fan.monitor.accept(fan.sample(pair.first,pair.second),pair.first));
    assert(fan.f.fan == (pair.first == 1 || pair.first == 4 ? FanRequest::Stop : FanRequest::Run));
  }
  assert(fan.f.calls == 3);
  for (int i = 0; i < 14; ++i) {
    Test q;
    q.f.corrupt = i == 0;
    q.f.fan_failed = i == 1;
    if (i >= 2 && i <= 5) q.f.protection = i-1;
    if (i == 6) q.f.output = 1;
    auto sample = q.sample(110);
    if (i == 7) sample.temperature.celsius = 60;
    if (i == 8) sample.temperature.celsius = std::numeric_limits<float>::quiet_NaN();
    if (i == 9) sample.sensor = ServiceResult::Failed;
    if (i == 10) sample.independent_ms = 111;
    if (i == 11) sample.independent = OutputReadback::Unknown;
    if (i == 12) sample.dps.telemetry.firmware_raw++;
    if (i == 13) sample.temperature.captured_at_ms = 1;
    assert(!q.monitor.accept(sample,110));
    assert(!q.monitor.reading(110).valid && !q.device.snapshot().output_requested);
    assert(q.device.snapshot().state == SafetyState::FaultLatched);
    assert(q.f.fan == FanRequest::Run && q.device.history().fault_event_count() == 1);
    assert(!q.device.acknowledge_fault(110));
    q.f.corrupt = q.f.fan_failed = false;
    q.f.protection = q.f.output = 0;
    assert(q.monitor.accept(q.sample(120),120));
    assert(!q.monitor.reading(120).valid);
    assert(q.device.acknowledge_fault(120) && !q.device.snapshot().output_requested);
    assert(!q.monitor.accept(q.sample(120),120));
  }
  std::cout << "Synthetic FC03, thermal, runtime, SCPI and MQTT chain passed\n";
}
