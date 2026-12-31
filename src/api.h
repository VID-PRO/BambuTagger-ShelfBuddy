#pragma once

#include <stdint.h>
#include <string>
#include <vector>

struct ShelfSwatch {
  int spool_id = 0;
  uint32_t rgb = 0x808080;
  std::string material;
  std::string color_name;
  std::string brand;
};

struct ShelfSlot {
  int location_id = 0;
  std::string name;
  std::string path;
  int max_spools = 0;
  std::vector<ShelfSwatch> swatches;
};

struct ShelfPage {
  int location_id = 0;
  std::string name;
  std::string path;
  std::vector<ShelfSlot> slots;
};

struct ShelfState {
  std::vector<ShelfPage> shelves;
  bool loaded = false;
  bool ok = false;
  std::string error;
  uint32_t generation = 0;
};

struct ShelfStatus {
  bool loaded = false;
  bool ok = false;
  bool error = false;
  uint32_t generation = 0;
};

void shelfApiBegin();
ShelfState shelfApiSnapshot();
ShelfStatus shelfApiStatus();
uint32_t shelfApiGeneration();
