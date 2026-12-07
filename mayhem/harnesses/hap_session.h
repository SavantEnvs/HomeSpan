// A HAP controller on the host side of the shim: it is paired with the accessory (its ID and
// Ed25519 key are installed as an admin controller), runs pair-verify (M1..M4) on a new
// connection through homeSpan.poll(), then sends ChaCha20-Poly1305 frames with the session key,
// exactly as an iOS controller does (HAP section 6.5).
#pragma once
#include <string>
#include <vector>
#include "hap_common.h"

struct HapController {
  uint8_t id[36];
  uint8_t ltpk[crypto_sign_PUBLICKEYBYTES], ltsk[crypto_sign_SECRETKEYBYTES];
  void init() {
    memcpy(id, "C0FFEE00-0000-4000-8000-00000000F022", 36);
    uint8_t seed[crypto_sign_SEEDBYTES];
    memset(seed, 0x42, sizeof(seed));  // fixed key: every run sees the same controller
    crypto_sign_seed_keypair(ltpk, ltsk, seed);
  }
  // the paired-controller list as the harness/test start every session with
  void install() const {
    HAPClient::controllerList.clear();
    HAPClient::controllerList.push_back(Controller((uint8_t *)id, (uint8_t *)ltpk, true));
  }
};

static std::string hs_post_tlv(const char *url, const TLV8 &t) {
  std::vector<uint8_t> body(t.pack_size());
  t.pack(body.data());
  std::string req = std::string("POST ") + url + " HTTP/1.1\r\nContent-Type: application/pairing+tlv8\r\nContent-Length: " +
                    std::to_string(body.size()) + "\r\n\r\n";
  req.append((const char *)body.data(), body.size());
  return req;
}

static bool hs_tlv_body(const std::string &resp, size_t from, TLV8 &out) {
  size_t b = resp.find("\r\n\r\n", from);
  if (b == std::string::npos || resp.size() <= b + 4) return false;
  out.unpack((uint8_t *)&resp[b + 4], resp.size() - b - 4);
  return true;
}

struct HapSession {
  NetworkClient conn;
  uint8_t c2a[32], a2c[32];
  uint64_t c2aN = 0, a2cN = 0;
  size_t rxDone = 0;  // bytes of conn.tx already consumed

  // send bytes and let homeSpan.poll() process them
  void sendRaw(const std::string &bytes) {
    conn.rx->assign(bytes);
    *conn.rxPos = 0;
    homeSpan.poll();
  }
  std::string newOutput() {
    std::string s = conn.tx->substr(rxDone);
    rxDone = conn.tx->size();
    return s;
  }

  // connect and run pair-verify; true once the accessory has switched to encrypted mode
  bool open(const HapController &ctl) {
    *conn.open = true;
    hs_pending_client = &conn;
    uint8_t csk[crypto_box_SECRETKEYBYTES], cpk[crypto_box_PUBLICKEYBYTES];
    memset(csk, 0x17, sizeof(csk));  // fixed ephemeral key: deterministic sessions
    crypto_scalarmult_curve25519_base(cpk, csk);
    TLV8 m1;
    m1.add(kTLVType_State, (uint64_t)pairState_M1);
    m1.add(kTLVType_PublicKey, sizeof(cpk), cpk);
    sendRaw(hs_post_tlv("/pair-verify", m1));
    TLV8 m2;
    if (!hs_tlv_body(newOutput(), 0, m2)) return false;
    auto pk = m2.find(kTLVType_PublicKey);
    if (m2.len(pk) != crypto_box_PUBLICKEYBYTES) return false;
    uint8_t apk[32], shared[32], sessionKey[32];
    memcpy(apk, pk->get(), 32);
    if (crypto_scalarmult_curve25519(shared, csk, apk) != 0) return false;
    HKDF::create(sessionKey, shared, 32, "Pair-Verify-Encrypt-Salt", "Pair-Verify-Encrypt-Info");
    // M3: sub-TLV {Identifier, Signature(iosCurvePK || ID || accessoryCurvePK)} encrypted with "PV-Msg03"
    uint8_t info[32 + 36 + 32];
    memcpy(info, cpk, 32);
    memcpy(info + 32, ctl.id, 36);
    memcpy(info + 68, apk, 32);
    uint8_t sig[crypto_sign_BYTES];
    crypto_sign_detached(sig, NULL, info, sizeof(info), ctl.ltsk);
    TLV8 sub;
    sub.add(kTLVType_Identifier, 36, ctl.id);
    sub.add(kTLVType_Signature, sizeof(sig), sig);
    std::vector<uint8_t> subPack(sub.pack_size());
    sub.pack(subPack.data());
    std::vector<uint8_t> enc(subPack.size() + crypto_aead_chacha20poly1305_IETF_ABYTES);
    crypto_aead_chacha20poly1305_ietf_encrypt(enc.data(), NULL, subPack.data(), subPack.size(), NULL, 0, NULL,
                                              (const unsigned char *)"\x00\x00\x00\x00PV-Msg03", sessionKey);
    TLV8 m3;
    m3.add(kTLVType_State, (uint64_t)pairState_M3);
    m3.add(kTLVType_EncryptedData, enc.size(), enc.data());
    sendRaw(hs_post_tlv("/pair-verify", m3));
    TLV8 m4;
    if (!hs_tlv_body(newOutput(), 0, m4)) return false;
    if (m4.len(m4.find(kTLVType_Error)) != -1) return false;
    HKDF::create(a2c, shared, 32, "Control-Salt", "Control-Read-Encryption-Key");
    HKDF::create(c2a, shared, 32, "Control-Salt", "Control-Write-Encryption-Key");
    return true;
  }

  static void nonce(uint8_t n[12], uint64_t c) {
    memset(n, 0, 4);
    memcpy(n + 4, &c, 8);  // little-endian counter, as HomeSpan's Nonce
  }
  // encrypt one HTTP message as <=1024-byte frames and hand it to the accessory
  void sendEncrypted(const std::string &plain) {
    std::string wire;
    for (size_t off = 0; off < plain.size() || (off == 0 && plain.empty()); ) {
      size_t n = std::min<size_t>(1024, plain.size() - off);
      uint8_t aad[2] = {(uint8_t)(n & 0xff), (uint8_t)(n >> 8)};
      std::vector<uint8_t> ct(n + 16);
      uint8_t nn[12];
      nonce(nn, c2aN++);
      crypto_aead_chacha20poly1305_ietf_encrypt(ct.data(), NULL, (const uint8_t *)plain.data() + off, n, aad, 2, NULL, nn, c2a);
      wire.append((const char *)aad, 2);
      wire.append((const char *)ct.data(), ct.size());
      off += n;
      if (n == 0) break;
    }
    sendRaw(wire);
  }
  // decrypt whatever the accessory sent since the last call ("" if a frame fails to verify)
  std::string readEncrypted() {
    std::string in = newOutput(), out;
    size_t p = 0;
    while (p + 2 <= in.size()) {
      size_t n = (uint8_t)in[p] | ((uint8_t)in[p + 1] << 8);
      if (p + 2 + n + 16 > in.size()) return "";
      std::vector<uint8_t> pt(n);
      uint8_t nn[12];
      nonce(nn, a2cN++);
      if (crypto_aead_chacha20poly1305_ietf_decrypt(pt.data(), NULL, NULL, (const uint8_t *)in.data() + p + 2, n + 16,
                                                    (const uint8_t *)in.data() + p, 2, nn, a2c) != 0)
        return "";
      out.append((const char *)pt.data(), n);
      p += 2 + n + 16;
    }
    return out;
  }
  void close() {
    conn.stop();
    homeSpan.poll();  // HomeSpan sees the disconnect, drops the HAPClient and its event subscriptions
  }
};
