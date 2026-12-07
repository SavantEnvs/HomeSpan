// Fuzz HomeSpan's WiFi-setup captive portal (src/Network.cpp): the HTTP server a phone talks to
// while the device runs its temporary access point. Network_HS::apConfigure() never returns on
// the host (it loops until a timeout and then reboots), so this harness does what one pass of
// its loop does with a received request: read it, check the header/Content-Length framing,
// NUL-terminate the form data, and call Network_HS::processRequest(), which serves
// POST /configure and POST /save (url-encoded form fields decoded by getFormValue() into the
// fixed ssid / password / setup-code buffers), GET /wifi-status, /homespan-landing, /cancel.
//
// Input: byte 0 picks what WiFi.status() reports while the request is served (bit 0 set: not
// connected, which runs GET /wifi-status's "Re-initiating connection" branch); the rest is the bytes
// the phone sends.
//
// State per input: a fresh Network_HS set up as apConfigure() does (scan, alarmTimeOut, apStatus;
// the rest zeroed as in homeSpan's global instance), the shim clock, and the two HomeSpan globals
// processRequest() writes: the WiFi wait counter (homeSpan.wifiTimeCounter, printed in the
// /configure and /wifi-status responses) and the HomeSpan status. Both are private to Span, so they
// are reset the way upstream resets them: by serving GET /homespan-landing (setStatus(HS_AP_CONNECTED)
// and wifiTimeCounter.reset()) on a scratch Network_HS, whose response is discarded. That is also
// the page a phone opens first in a real portal session.
#include <cstddef>
#include <cstdint>
#include <vector>
#include "hap_common.h"

static uint64_t hs_initial_ms;

static void hs_portal_reset() {
  hs_now_ms = hs_initial_ms;
  Network_HS scratch{};
  char req[] = "GET /homespan-landing HTTP/1.1";
  char form[] = "";
  scratch.processRequest(req, form);
}

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  hs_fuzz_setup();
  hs_initial_ms = hs_now_ms;
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  hs_wifi_status = (data[0] & 1) ? WL_DISCONNECTED : WL_CONNECTED;
  data++;
  size--;
  hs_portal_reset();

  Network_HS net{};  // fresh portal state; zeroed like the global homeSpan.network it stands for
  net.scan();
  net.alarmTimeOut = millis() + net.lifetime;  // as apConfigure() does before serving requests
  net.apStatus = 0;
  if (size > (size_t)net.MAX_HTTP) {  // apConfigure() answers 400 and reads nothing
    net.badRequestError();
    return 0;
  }
  // the framing apConfigure() applies before processRequest() (Network.cpp, "process Client")
  std::vector<char> httpBuf(data, data + size);
  httpBuf.push_back('\0');
  char *body = httpBuf.data();
  char *p = strstr(body, "\r\n\r\n");
  if (!p) {
    net.badRequestError();
    return 0;
  }
  *p = '\0';
  char *content = p + 4;
  int cLen = 0;
  if ((p = strstr(body, "Content-Length: "))) cLen = atoi(p + 16);
  if (size != strlen(body) + 4 + cLen) {
    net.badRequestError();
    return 0;
  }
  content[cLen] = '\0';
  net.processRequest(body, content);
  for (int i = 0; i < net.numSSID; i++) free(net.ssidList[i]);
  free(net.ssidList);
  Serial.out.clear();
  return 0;
}
