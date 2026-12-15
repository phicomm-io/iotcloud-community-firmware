#pragma once
#include <ArduinoJson.h>
#include <cstring>
extern "C" {
#include "store.h"
#include "protocol/scene.h"
}

// ArduinoJson emits binary bytes, including NULs. Buffer small writes without
// holding a second complete MessagePack record beside the SCN3 layout text.
class ScreenConfigWriter {
  bry_store_sink sink;
  void *target;
  uint8_t bytes[256];
  size_t used = 0;
  bool failed = false;
public:
  ScreenConfigWriter(bry_store_sink sink, void *target): sink(sink), target(target) {}
  bool flush() {
    if (failed) return false;
    if (used && !sink(target, bytes, used)) {
      failed = true;
      return false;
    }
    used = 0;
    return true;
  }
  size_t write(uint8_t value) { return write(&value, 1); }
  size_t write(const uint8_t *data, size_t size) {
    if (failed) return 0;
    size_t written = 0;
    while (written < size) {
      size_t count = sizeof(bytes) - used;
      if (count > size - written) count = size - written;
      std::memcpy(bytes + used, data + written, count);
      used += count;
      written += count;
      if (used == sizeof(bytes) && !flush()) return 0;
    }
    return written;
  }
};
// Schema 2 stores layout as a MessagePack str16. Append its payload in
// chunks after the last map key, so the entire Base64 string never lives in RAM.
static constexpr size_t screenLayoutTextBytes = (SCENE_BYTES + 2) / 3 * 4;
static_assert(screenLayoutTextBytes <= 65535, "layout exceeds str16");
struct ScreenConfigStream {
  const JsonDocument &doc;
  bool (*writeLayout)(ScreenConfigWriter &);
};
static bool screenProduceConfig(void *context, bry_store_sink sink, void *target) {
  const auto &stream = *static_cast<ScreenConfigStream *>(context);
  ScreenConfigWriter writer(sink, target);
  return serializeMsgPack(stream.doc, writer) == measureMsgPack(stream.doc) &&
         stream.writeLayout(writer) && writer.flush();
}
static bool screenPersistConfig(bry_store *store, JsonDocument &doc,
                                bool (*writeLayout)(ScreenConfigWriter &)) {
  static const char header[] = {char(0xda), char(screenLayoutTextBytes >> 8),
                                char(screenLayoutTextBytes & 255)};
  doc["layout"] = serialized(header, sizeof(header));
  if (doc.overflowed()) return false;
  ScreenConfigStream stream{doc, writeLayout};
  return bry_store_save_stream(store, measureMsgPack(doc) + screenLayoutTextBytes,
                               screenProduceConfig, &stream);
}
