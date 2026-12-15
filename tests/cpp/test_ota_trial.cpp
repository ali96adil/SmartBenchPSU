#include "ota_boot.hpp"
#include "esp_ota_ops.h"

#include <cassert>
#include <iostream>
#include <string_view>

using namespace smartbenchpsu::update;

struct Fake {
  esp_partition_t app{ESP_PARTITION_TYPE_APP, 16};
  esp_ota_img_states_t state{ESP_OTA_IMG_PENDING_VERIFY};
  bool missing{}, read_error{}, no_fallback{}, confirm_error{}, no_change{}, rollback_error{};
  unsigned writes{}, resets{};
} chip;

const esp_partition_t* esp_ota_get_running_partition() {
  return chip.missing ? nullptr : &chip.app;
}
int esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t* out) {
  if (chip.read_error) return ESP_FAIL;
  *out = chip.state;
  return ESP_OK;
}
bool esp_ota_check_rollback_is_possible() { return !chip.no_fallback; }
int esp_ota_mark_app_valid_cancel_rollback() {
  ++chip.writes;
  if (!chip.no_change) chip.state = ESP_OTA_IMG_VALID;
  return chip.confirm_error ? ESP_FAIL : ESP_OK;
}
int esp_ota_mark_app_invalid_rollback_and_reboot() {
  ++chip.resets;
  if (chip.rollback_error) return ESP_FAIL;
  chip.app.subtype = ESP_PARTITION_SUBTYPE_APP_FACTORY;
  return ESP_OK;
}

int main() {
  constexpr CandidateFacts good{true,true,true,true,true,true,1,2};
  constexpr Health healthy{true,true,true};
  EspBootPort locked;
  EspBootPort port(true);
  assert(std::string_view(image_name(locked.running())) == "pending");
  assert(!locked.confirm() && !locked.request_rollback());
  for (int i = 0; i < 7; ++i) {
    chip = {};
    switch (i) {
      case 0: chip.missing = true; break;
      case 1: chip.read_error = true; break;
      case 2: chip.state = ESP_OTA_IMG_NEW; break;
      case 3: chip.state = ESP_OTA_IMG_ABORTED; break;
      case 4: chip.state = ESP_OTA_IMG_INVALID; break;
      case 5: chip.state = ESP_OTA_IMG_UNDEFINED; break;
      case 6: chip.no_fallback = true; break;
    }
    BootTrial trial(port);
    assert(trial.start(good, 0, 50) == Outcome::RecoveryRequired);
    assert(!chip.writes && !chip.resets);
  }
  chip = {};
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
  BootTrial disabled(port);
  assert(disabled.start(good, 0, 100) == Outcome::RecoveryRequired);
  assert(disabled.finish(healthy, 1, true) == Outcome::RecoveryRequired);
  assert(!port.confirm() && !port.request_rollback());
  assert(!chip.writes && !chip.resets);
  std::cout << "Disabled OTA write paths passed\n";
#else
  // Model a bootloader abandoning an unconfirmed trial after a power cut.
  // Volatile policy state is lost, only the simulated boot selection survives.
  {
    BootTrial interrupted(port);
    assert(interrupted.start(good, 0, 100) == Outcome::Testing);
    assert(interrupted.poll(50, true) == Outcome::Testing);
  }
  assert(chip.state == ESP_OTA_IMG_PENDING_VERIFY && !chip.writes && !chip.resets);
  chip.app.subtype = ESP_PARTITION_SUBTYPE_APP_FACTORY;
  BootTrial after_reset(port);
  assert(after_reset.start({}, 0, 0) == Outcome::Normal);
  assert(!chip.writes && !chip.resets);
  chip = {};
  BootTrial first(port);
  assert(first.start(good, 10, 100) == Outcome::Testing);
  assert(first.start(good, 90, 1000) == Outcome::Testing);
  assert(first.poll(109, true) == Outcome::Testing);
  assert(first.finish(healthy, 109, true) == Outcome::Confirmed);
  assert(first.finish({}, 110, false) == Outcome::Confirmed);
  BootTrial next_boot(port);
  assert(next_boot.start({}, 0, 0) == Outcome::Normal && chip.writes == 1);
  for (int i = 0; i < 13; ++i) {
    chip = {};
    BootTrial trial(port);
    auto facts = good;
    if (i == 0) facts.digest_verified = false;
    if (i == 1) facts.candidate_version = facts.installed_version;
    if (i == 2) facts.signature_verified = false;
    if (i == 3) facts.target_matches = false;
    const auto initial = trial.start(facts, 10, i == 4 ? 60001 : 100);
    if (i < 5) assert(initial == Outcome::RollbackRequested);
    else {
      assert(initial == Outcome::Testing);
      if (i == 5) trial.poll(110, true);
      if (i == 6) trial.poll(9, true);
      if (i == 7) trial.finish({false,true,true}, 20, true);
      if (i == 8) trial.finish({true,false,true}, 20, true);
      if (i == 9) trial.finish({true,true,false}, 20, true);
      if (i == 10 || i == 11) {
        chip.no_change = true;
        chip.confirm_error = i == 10;
        trial.finish(healthy, 20, true);
      }
      if (i == 12) trial.finish(healthy, 110, true);
    }
    assert(trial.outcome() == Outcome::RollbackRequested);
    assert(trial.finish(healthy, 120, true) == Outcome::RollbackRequested);
    assert(chip.resets == 1 && port.running() == Image::Factory);
    BootTrial restored(port);
    assert(restored.start({}, 0, 0) == Outcome::Normal && chip.resets == 1);
  }
  for (int i = 0; i < 7; ++i) {
    chip = {};
    BootTrial trial(port);
    auto facts = good;
    if (i == 0) facts.output_off_confirmed = false;
    if (i == 1) facts.partition_layout_qualified = false;
    if (i == 2) facts.recovery_path_qualified = false;
    trial.start(facts, 0, 100);
    if (i == 3) trial.poll(1, false);
    if (i == 4) chip.no_fallback = true;
    if (i == 5) chip.confirm_error = true;  // Error despite valid readback.
    if (i == 6) chip.rollback_error = true;
    assert(trial.finish(healthy, i == 6 ? 100 : 2, true) == Outcome::RecoveryRequired);
    assert(trial.poll(200, true) == Outcome::RecoveryRequired);
    assert(chip.resets == (i == 6 ? 1U : 0U));
  }
  std::cout << "OTA boot trial, confirmation and rollback simulations passed\n";
#endif
}
