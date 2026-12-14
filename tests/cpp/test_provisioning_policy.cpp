#include "smartbenchpsu/provisioning_policy.hpp"

#include <iostream>

using namespace smartbenchpsu::provisioning;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

StartFacts ReadyFacts() { return {true, true, true, true, false}; }

}  // namespace

int main() {
  ProvisioningPolicy policy;
  CHECK(policy.state() == State::Disabled);
  CHECK(!policy.start(Transport::SetupAccessPoint, StartFacts{}, 100U, 1000U));

  auto facts = ReadyFacts();
  CHECK(!policy.start(Transport::Ble, facts, 100U, 0U));
  CHECK(!policy.start(Transport::Ble, facts, 100U,
                      kMaxProvisioningSessionMs + 1U));

  auto missing_material = facts;
  missing_material.per_device_secure_material_available = false;
  CHECK(!policy.start(Transport::SetupAccessPoint, missing_material, 100U,
                      5000U));
  auto missing_storage = facts;
  missing_storage.encrypted_credential_store_ready = false;
  CHECK(!policy.start(Transport::Ble, missing_storage, 100U, 5000U));
  auto output_unknown = facts;
  output_unknown.output_off_confirmed = false;
  CHECK(!policy.start(Transport::Ble, output_unknown, 100U, 5000U));
  auto no_local_authorization = facts;
  no_local_authorization.local_pairing_authorized = false;
  CHECK(!policy.start(Transport::Ble, no_local_authorization, 100U, 5000U));

  auto wifi_works = facts;
  wifi_works.saved_wifi_usable = true;
  CHECK(!policy.start(Transport::SetupAccessPoint, wifi_works, 100U, 5000U));

  CHECK(policy.start(Transport::SetupAccessPoint, facts, 100U, 5000U));
  CHECK(policy.state() == State::Active);
  CHECK(policy.transport() == Transport::SetupAccessPoint);
  CHECK(policy.remaining_ms(100U, true) == 5000U);
  CHECK(policy.remaining_ms(2100U, true) == 3000U);
  CHECK(!policy.complete(2100U, false, true, true));
  CHECK(policy.state() == State::Active);
  CHECK(!policy.complete(2100U, true, false, true));
  CHECK(policy.complete(2100U, true, true, true));
  CHECK(policy.state() == State::Completed);
  CHECK(!policy.complete(2200U, true, true, true));

  CHECK(policy.start(Transport::Ble, facts, 3000U, 1000U));
  CHECK(policy.transport() == Transport::Ble);
  policy.poll(3999U, true);
  CHECK(policy.state() == State::Active);
  CHECK(policy.remaining_ms(3999U, true) == 1U);
  policy.poll(4000U, true);
  CHECK(policy.state() == State::Expired);
  CHECK(policy.remaining_ms(4000U, true) == 0U);

  CHECK(policy.start(Transport::Ble, facts, 5000U, 1000U));
  policy.poll(4999U, true);
  CHECK(policy.state() == State::Expired);

  CHECK(policy.start(Transport::Ble, facts, 5000U, 1000U));
  policy.cancel();
  CHECK(policy.state() == State::Cancelled);
  CHECK(!policy.start(static_cast<Transport>(255U), facts, 6000U, 1000U));

  CHECK(!policy.start(Transport::Ble, facts, UINT64_MAX - 1, 2));
  CHECK(policy.start(Transport::Ble, facts, 6000, 1000));
  policy.poll(6500, true);
  CHECK(!policy.complete(6400, true, true, true));
  CHECK(policy.state() == State::Expired);
  CHECK(policy.start(Transport::Ble, facts, 7000, 1000));
  CHECK(!policy.complete(7001, true, true, false));
  CHECK(policy.state() == State::Cancelled);
  CHECK(!policy.complete(7002, true, true, true));

  CHECK(policy.start(Transport::SetupAccessPoint, facts, 8000, 1000));
  CHECK(policy.remaining_ms(9000, true) == 0);
  CHECK(!policy.complete(8500, true, true, true));
  CHECK(policy.state() == State::Expired);
  CHECK(policy.start(Transport::Ble, facts, 10000, 1000));
  policy.poll(10001, false);
  CHECK(policy.state() == State::Cancelled);

  std::cout << "Provisioning policy checks PASS" << std::endl;
  return 0;
}
