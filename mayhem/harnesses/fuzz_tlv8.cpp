// Fuzz HomeSpan's TLV8 codec (src/TLV8.cpp), which parses every HAP pairing body
// (POST /pair-setup, /pair-verify, /pairings) and the sub-TLVs inside them.
//
// Input layout: byte 0 picks where the stream is split for two unpack() calls (the parser is
// resumable across reads, as HAP.cpp feeds it chunk by chunk), byte 1 picks the chunk size for
// a resumable pack(); the rest is the TLV8 stream.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <vector>

#include "TLV8.h"

static const TLV8_names names[] = {{1, "ONE"}, {6, "STATE"}, {7, "ERROR"}};

static std::vector<uint8_t> packAll(const TLV8 &t) {
  std::vector<uint8_t> out(t.pack_size());
  size_t n = t.pack(out.data());
  if (n != out.size()) abort();
  return out;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 2) return -1;
  uint8_t splitSel = data[0], chunkSel = data[1];
  data += 2;
  size -= 2;
  Serial.out.clear();

  std::vector<uint8_t> buf(data, data + size);
  TLV8 tlv(names, 3);
  size_t split = size ? (splitSel % (size + 1)) : 0;
  if (split > 0) tlv.unpack(buf.data(), split);
  if (size > split) tlv.unpack(buf.data() + split, size - split);

  // whole-buffer pack must equal osprint() and a chunked pack
  std::vector<uint8_t> packed = packAll(tlv);
  std::ostringstream os;
  tlv.osprint(os);
  std::string s = os.str();
  if (s.size() != packed.size() || (s.size() && memcmp(s.data(), packed.data(), s.size()))) abort();

  size_t chunk = (chunkSel % 16) + 1;
  std::vector<uint8_t> chunked;
  std::vector<uint8_t> tmp(chunk);
  tlv.pack_init();
  for (size_t n; (n = tlv.pack(tmp.data(), chunk)) > 0;) chunked.insert(chunked.end(), tmp.begin(), tmp.begin() + n);
  if (chunked != packed) abort();

  // re-parsing what we packed must be a fixed point
  if (!packed.empty()) {
    TLV8 again;
    again.unpack(packed.data(), packed.size());
    if (packAll(again) != packed) abort();
  }

  // the accessors HAP.cpp uses on received records
  for (auto it = tlv.begin(); it != tlv.end(); it++) {
    (void)tlv.find(it->getTag());
    (void)tlv.len(it);
    if (it->getLen() <= 8) (void)it->getVal<uint64_t>();
    TLV8 sub;
    sub.unpack(it);
    if (!sub.empty()) (void)packAll(sub);
  }
  tlv.print();
  tlv.printAll();
  return 0;
}
