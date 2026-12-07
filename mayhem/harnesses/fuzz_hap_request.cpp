// Fuzz HomeSpan's HAP HTTP server on an unpaired (plaintext) connection, through the public
// homeSpan.poll() loop: poll() accepts the connection and calls HAPClient::processRequest(),
// which parses the request line, headers and Content-Length, then dispatches POST /pair-setup,
// /pair-verify, /pairings (TLV8 bodies, SRP, Curve25519, tlvRespond()), GET /accessories,
// GET /characteristics?id=..., PUT /characteristics and /prepare, and the web log page
// GET /status (whose ?refresh= value goes through Network_HS::getFormValue()).
// The fuzz input is the bytes the client sends on the new TCP connection.
#include <cstddef>
#include <cstdint>
#include "hap_common.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  hs_fuzz_setup();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  hs_fuzz_begin_input();  // post-setup clock, no timed writes left from earlier inputs
  NetworkClient conn;
  conn.rx->assign((const char *)data, size);
  *conn.open = true;
  hs_pending_client = &conn;
  homeSpan.poll();  // accept + processRequest (a new connection also resets pair-setup to M1)
  conn.stop();
  hs_fuzz_tick();
  homeSpan.poll();  // sees the disconnect and drops the HAPClient (clearNotify)
  Serial.out.clear();
  return 0;
}
