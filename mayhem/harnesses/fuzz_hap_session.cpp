// Fuzz HomeSpan's HAP server on a verified (encrypted) session, through homeSpan.poll().
// Per input, a paired admin controller connects and completes pair-verify, then sends the
// fuzz input as one or more encrypted HTTP requests: HAPClient::receiveEncrypted() decrypts
// them, processRequest() dispatches GET /accessories and /characteristics, PUT /characteristics
// (Span::updateCharacteristics JSON), PUT /prepare (timed writes), POST /pairings (add / remove /
// list) and replies through sendEncrypted(). Event notifications and checkTimedWrites() run
// from poll(); each input starts from the post-setup clock with no timed writes, the clock
// advances 1 s between requests and 60 s at the end, so prepared timed writes expire inside
// the input.
//
// Input: requests separated by the 4-byte marker "\xffHS\xff" (at most 16 per input).
#include <cstddef>
#include <cstdint>
#include "hap_session.h"

static HapController ctl;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  ctl.init();
  hs_fuzz_setup();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // per-input state: the clock, the timed writes, the paired-controller list and the
  // characteristic values
  hs_fuzz_begin_input();
  ctl.install();
  hs_on->setVal(0, false);
  hs_bright->setVal(50, false);
  hs_active->setVal(0, false);
  hs_speed->setVal(25, false);

  HapSession s;
  if (!s.open(ctl)) abort();  // pair-verify with a valid controller must succeed
  std::string in((const char *)data, size);
  static const std::string sep("\xffHS\xff", 4);
  size_t pos = 0;
  for (int n = 0; n < 16; n++) {
    size_t e = in.find(sep, pos);
    s.sendEncrypted(in.substr(pos, e == std::string::npos ? std::string::npos : e - pos));
    s.readEncrypted();
    hs_now_ms += 1000;
    homeSpan.poll();  // notifications for anything the request changed
    if (e == std::string::npos) break;
    pos = e + sep.size();
  }
  hs_fuzz_tick();
  homeSpan.poll();  // checkTimedWrites() expires prepared writes
  s.close();
  Serial.out.clear();
  return 0;
}
