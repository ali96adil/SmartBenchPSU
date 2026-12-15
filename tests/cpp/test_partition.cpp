#include "ota_partition.hpp"
#include <cassert>
#include <cstring>
using namespace smartbenchpsu::update;
static esp_partition_t a{1,1,16,32}, b{2,1,17,32};
static int fail, starts, selected, aborted;
static unsigned char memory[32];
Part esp_ota_get_running_partition() { return &a; }
Part esp_ota_get_boot_partition() { return fail==1 ? &b : &a; }
Part esp_ota_get_next_update_partition(Part) { return fail==2 ? &a : &b; }
int esp_ota_get_state_partition(Part,esp_ota_img_states_t* s) {
  *s = fail==3 ? ESP_OTA_IMG_PENDING_VERIFY : ESP_OTA_IMG_VALID;
  return ESP_OK;
}
int esp_ota_begin(Part p,std::size_t,unsigned*) { assert(p==&b); ++starts; return ESP_OK; }
int esp_ota_write(unsigned,const void* src,std::size_t n) {
  std::memcpy(memory,src,n);
  return fail==4;
}
int esp_ota_end(unsigned) { return fail==5; }
int esp_partition_read(Part p,std::size_t off,void* dst,std::size_t n) {
  assert(p==&b);
  std::memcpy(dst,memory+off,n);
  return fail==6;
}
int esp_ota_set_boot_partition(Part p) { assert(p==&b); ++selected; return ESP_OK; }
int esp_ota_abort(unsigned) { ++aborted; return ESP_OK; }
// Test double for the independently exercised cryptographic verifier.
Verification smartbenchpsu::update::verify_image(const Trust&,Bytes,Bytes,ImageReader& r,VerifiedImage& out) {
  unsigned char data[2]{};
  if (r.length()!=2 || !r.read(0,data,2) || data[0]!=42) return Verification::BadDigest;
  out = {Digest{42},2,2};
  return Verification::Verified;
}
int main() {
  for (fail=0;fail<=9;++fail) {
    starts=selected=aborted=0;
    PartitionStage port({{},"mock",1,32},{},{},fail!=9);
    assert(!port.select_verified());
    const bool started=port.begin_inactive(2);
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    assert(started==(fail==0 || (fail>=4 && fail<=8)));
#else
    assert(!started && !starts);
#endif
    if (!started) continue;
    const unsigned char bytes[]{42,1};
    if (port.append(bytes,2)) {
      if (fail==7) memory[0]^=1;
      const bool ok=port.verify_inactive(Digest{42},2,fail==8?3:2);
      assert(ok==(fail==0));
      assert(port.select_verified()==ok);
    }
    assert(!port.select_verified() && selected==(fail==0));
    assert(port.abandon_inactive() && aborted==(fail==4));
  }
}
