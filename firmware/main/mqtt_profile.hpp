#pragma once

namespace smartbenchpsu::home::direct {
// Same fixed layout as scripts/mqtt_profile.py (version and big-endian port).
struct ProfileData {
  unsigned char version, high, low;
  char host[128], clock[128], id[33], user[65], password[129], ca[3073];
};
static_assert(sizeof(ProfileData)==3559);
}  // namespace smartbenchpsu::home::direct
