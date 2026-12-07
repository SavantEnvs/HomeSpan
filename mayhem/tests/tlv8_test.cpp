// Known-answer tests for HomeSpan's TLV8 codec (src/TLV8.cpp). Upstream ships no tests; these
// check the HAP TLV8 encoding rules (records > 255 bytes split into fragments, little-endian
// integers of 1/2/4/8 bytes, adjacent fragments merged on parse) against fixed byte strings.
// Prints one "PASS <name>" / "FAIL <name>" line per test.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#include "TLV8.h"

static int fails = 0;
static void check(bool ok, const char *name) {
  printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) fails++;
}
static std::vector<uint8_t> pk(const TLV8 &t) {
  std::vector<uint8_t> v(t.pack_size());
  t.pack(v.data());
  return v;
}

int main() {
  {  // integers use the smallest of 1/2/4/8 bytes
    TLV8 t;
    t.add(6, (uint64_t)3);
    t.add(1, (uint64_t)0x1234);
    t.add(2, (uint64_t)0x010000);
    t.add(3, (uint64_t)0x0100000000ULL);
    std::vector<uint8_t> want = {6, 1, 3, 1, 2, 0x34, 0x12, 2, 4, 0, 0, 1, 0, 3, 8, 0, 0, 0, 0, 1, 0, 0, 0};
    check(pk(t) == want, "pack_integers");
    check(t.pack_size() == want.size(), "pack_size_integers");
  }
  {  // a 300-byte value is fragmented into 255 + 45
    std::vector<uint8_t> val(300);
    for (int i = 0; i < 300; i++) val[i] = (uint8_t)i;
    TLV8 t;
    t.add(9, val.size(), val.data());
    std::vector<uint8_t> p = pk(t);
    check(p.size() == 304 && p[0] == 9 && p[1] == 255 && p[257] == 9 && p[258] == 45 && p[2] == 0 &&
              p[256] == 254 && p[259] == 255 && p[303] == (uint8_t)299,
          "pack_fragmented");
    TLV8 u;
    int phase = u.unpack(p.data(), p.size());
    check(phase == 0 && u.size() == 1 && u.len(u.find(9)) == 300 && memcmp(u.find(9)->get(), val.data(), 300) == 0,
          "unpack_merges_fragments");
  }
  {  // parse in two chunks split mid-value; read back values
    uint8_t in[] = {6, 1, 2, 3, 3, 'a', 'b', 'c', 7, 0, 1, 2, 0x34, 0x12};
    TLV8 t;
    int ph1 = t.unpack(in, 6);
    int ph2 = t.unpack(in + 6, sizeof(in) - 6);
    check(ph1 == 2 && ph2 == 0, "unpack_resumable_phase");
    check(t.size() == 4, "unpack_record_count");
    check(t.find(6)->getVal() == 2, "getVal_state");
    check(t.len(t.find(3)) == 3 && memcmp(t.find(3)->get(), "abc", 3) == 0, "unpack_bytes");
    check(t.len(t.find(7)) == 0, "unpack_empty_record");
    check(t.find(1)->getVal() == 0x1234, "getVal_le16");
    check(t.len(t.find(42)) == -1, "find_missing");
    std::vector<uint8_t> want(in, in + sizeof(in));
    check(pk(t) == want, "roundtrip");
    std::ostringstream os;
    t.osprint(os);
    check(os.str() == std::string((char *)in, sizeof(in)), "osprint");
  }
  {  // chunked pack, small output buffer
    uint8_t in[] = {1, 5, 'h', 'e', 'l', 'l', 'o', 2, 1, 9};
    TLV8 t;
    t.unpack(in, sizeof(in));
    std::vector<uint8_t> out;
    uint8_t b[3];
    t.pack_init();
    for (size_t n; (n = t.pack(b, 3)) > 0;) out.insert(out.end(), b, b + n);
    check(out == std::vector<uint8_t>(in, in + sizeof(in)), "pack_chunked");
  }
  {  // sub-TLV nested in a record, and print() text
    TLV8 sub;
    sub.add(1, (uint64_t)5);
    TLV8 t;
    t.add(10, sub);
    std::vector<uint8_t> want = {10, 3, 1, 1, 5};
    check(pk(t) == want, "pack_subtlv");
    TLV8 back;
    back.unpack(t.find(10));
    check(back.size() == 1 && back.find(1)->getVal() == 5, "unpack_subtlv");
    static const TLV8_names names[] = {{1, "kTLVType_Identifier"}};
    TLV8 named(names, 1);
    named.add(1, (uint64_t)5);
    named.add(2, 2, (const uint8_t *)"\xAB\xCD");
    Serial.out.clear();
    named.print();
    check(Serial.out == "kTLVType_Identifier(1) 05 [5]\n2(2) ABCD [52651]\n", "print");
  }
  printf("RESULT %d failed\n", fails);
  return fails ? 1 : 0;
}
