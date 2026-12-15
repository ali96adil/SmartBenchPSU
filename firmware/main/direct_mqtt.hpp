#pragma once
#include "home.hpp"

namespace smartbenchpsu::home::direct {
// Owned by the home task. Never run on the safety supervisor or MQTT callback.
const char* phase();
void request_reload();
void tick(bool station, Metrics metrics);
}  // namespace smartbenchpsu::home::direct
