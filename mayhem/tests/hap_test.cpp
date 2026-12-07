// Known-answer tests for HomeSpan's HAP server, driven like the fuzz target: a client connects
// and sends one HTTP request, homeSpan.poll() answers it. Checks the status line and body of
// the replies for an unpaired controller. Prints one "PASS <name>" / "FAIL <name>" line per test.
#include <cstdio>
#include <string>
#include "../harnesses/hap_session.h"

static int fails = 0;
static void check(bool ok, const char *name) {
  printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) fails++;
}

static std::string request(const std::string &req) {
  NetworkClient conn;
  conn.rx->assign(req);
  *conn.open = true;
  hs_pending_client = &conn;
  homeSpan.poll();
  conn.stop();
  homeSpan.poll();
  return *conn.tx;
}

static bool has(const std::string &h, const std::string &n) { return h.find(n) != std::string::npos; }

int main() {
  hs_fuzz_setup();

  std::string r = request("GET /accessories HTTP/1.1\r\nHost: x\r\n\r\n");
  check(r.rfind("HTTP/1.1 470 Connection Authorization Required", 0) == 0, "accessories_requires_pairing");

  r = request("GET /characteristics?id=1.10 HTTP/1.1\r\n\r\n");
  check(r.rfind("HTTP/1.1 470", 0) == 0, "characteristics_requires_pairing");

  r = request("GET /nothing HTTP/1.1\r\n\r\n");
  check(r.rfind("HTTP/1.1 4", 0) == 0, "unknown_url_rejected");

  r = request("GET /x HTTP/1.1\r\nContent-Length: 5\r\n\r\nab");
  check(r.rfind("HTTP/1.1 400 Bad Request", 0) == 0, "content_length_mismatch");

  // pair-setup M1 -> M2: state=2, 16-byte salt, 384-byte SRP public key
  std::string m1 = std::string("\x00\x01\x00\x06\x01\x01", 6);
  r = request("POST /pair-setup HTTP/1.1\r\nContent-Type: application/pairing+tlv8\r\nContent-Length: 6\r\n\r\n" + m1);
  check(r.rfind("HTTP/1.1 200 OK", 0) == 0 && has(r, "Content-Type: application/pairing+tlv8"), "pair_setup_m2_status");
  size_t b = r.find("\r\n\r\n");
  TLV8 t;
  if (b != std::string::npos && r.size() > b + 4) t.unpack((uint8_t *)&r[b + 4], r.size() - b - 4);
  check(t.len(t.find(kTLVType_State)) == 1 && *t.find(kTLVType_State)->get() == 2, "pair_setup_m2_state");
  check(t.len(t.find(kTLVType_Salt)) == 16, "pair_setup_m2_salt");
  check(t.len(t.find(kTLVType_PublicKey)) == 384, "pair_setup_m2_pubkey");

  // pair-verify M3 without M1 is answered with an error TLV
  std::string m3 = std::string("\x06\x01\x03", 3);
  r = request("POST /pair-verify HTTP/1.1\r\nContent-Type: application/pairing+tlv8\r\nContent-Length: 3\r\n\r\n" + m3);
  b = r.find("\r\n\r\n");
  TLV8 e;
  if (b != std::string::npos && r.size() > b + 4) e.unpack((uint8_t *)&r[b + 4], r.size() - b - 4);
  check(r.rfind("HTTP/1.1 200 OK", 0) == 0 && e.len(e.find(kTLVType_Error)) == 1, "pair_verify_out_of_order_error");

  // verified session: pair-verify as a paired admin controller, then encrypted requests
  HapController ctl;
  ctl.init();
  ctl.install();
  HapSession hs;
  check(hs.open(ctl), "pair_verify_session");
  hs.sendEncrypted("GET /accessories HTTP/1.1\r\n\r\n");
  r = hs.readEncrypted();
  check(r.rfind("HTTP/1.1 200 OK", 0) == 0 && has(r, "Content-Type: application/hap+json") && has(r, "\"aid\":1") &&
            has(r, "\"type\":\"43\"") && has(r, "\"iid\":9"),
        "encrypted_get_accessories");
  std::string put = "{\"characteristics\":[{\"aid\":1,\"iid\":5,\"value\":1},{\"aid\":1,\"iid\":6,\"value\":80}]}";
  hs.sendEncrypted("PUT /characteristics HTTP/1.1\r\nContent-Type: application/hap+json\r\nContent-Length: " +
                   std::to_string(put.size()) + "\r\n\r\n" + put);
  r = hs.readEncrypted();
  check(r.rfind("HTTP/1.1 204 No Content", 0) == 0, "encrypted_put_characteristics");
  hs.sendEncrypted("GET /characteristics?id=1.5,1.6 HTTP/1.1\r\n\r\n");
  r = hs.readEncrypted();
  check(r.rfind("HTTP/1.1 200 OK", 0) == 0 && has(r, "{\"characteristics\":[{\"iid\":5,\"value\":1,\"aid\":1},{\"iid\":6,\"value\":80,\"aid\":1}]}"),
        "encrypted_get_characteristics");
  check(hs_bright->getVal() == 80, "characteristic_value_updated");
  hs.close();

  // setup portal (Network_HS::processRequest), with the form data framed as apConfigure() does
  {
    Network_HS net;
    net.scan();
    char b1[] = "POST /configure HTTP/1.1\r\nContent-Type: application/x-www-form-urlencoded";
    char f1[] = "network=My+Home%20Net&pwd=s3cr%21t";
    net.processRequest(b1, f1);
    std::string out = *net.client.tx;
    check(out.rfind("HTTP/1.1 200 OK", 0) == 0 && has(out, "<p><b>My Home Net</b></p>"), "portal_configure_decodes_ssid");
    check(!strcmp(net.wifiData.ssid, "My Home Net") && !strcmp(net.wifiData.pwd, "s3cr!t"), "portal_configure_stores_credentials");
    net.client.tx->clear();
    char b2[] = "POST /save HTTP/1.1";
    char f2[] = "code=12345678";
    net.processRequest(b2, f2);
    check(has(*net.client.tx, "Disallowed Setup Code") && net.apStatus == 0, "portal_save_rejects_simple_code");
    net.client.tx->clear();
    char f3[] = "code=46637726";
    net.processRequest(b2, f3);
    check(has(*net.client.tx, "Settings saved!") && net.apStatus == 1 && !strcmp(net.setupCode, "46637726"), "portal_save_accepts_code");
  }

  printf("RESULT %d failed\n", fails);
  return fails ? 1 : 0;
}
