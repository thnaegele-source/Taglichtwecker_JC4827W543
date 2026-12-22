// Liest statt des JPEGs die daraus erzeugten Rohdaten (tools/sim/run.sh)
#pragma once
#include <Arduino.h>
enum { ESP_OK = 0, JPG_SCALE_NONE = 0 };
typedef size_t (*jpg_reader_cb)(void *, size_t, uint8_t *, size_t);
typedef bool (*jpg_writer_cb)(void *, uint16_t, uint16_t, uint16_t, uint16_t, uint8_t *);
inline int esp_jpg_decode(size_t, int, jpg_reader_cb, jpg_writer_cb writer, void *arg) {
  FILE *f = fopen("build/panorama.rgb", "rb");
  if (!f) return -1;
  uint8_t line[480 * 3];
  for (int y = 0; y < 272 && fread(line, 1, sizeof(line), f); y++) writer(arg, 0, y, 480, 1, line);
  fclose(f);
  return ESP_OK;
}
