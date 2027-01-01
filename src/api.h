#pragma once

#include <stdint.h>
#include <string>
#include <vector>

struct ShelfSwatch {
  int spool_id = 0;
  uint32_t rgb = 0x808080;
  int fill_pct = -1;  // remaining filament 0-100, -1 = unknown
  bool in_printer = false; // spool is assigned to a printer AMS/external slot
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

// Result of the most recent RFID tag lookup / assignment.
struct ShelfScanState {
  uint32_t revision = 0;
  bool has_tag = false;        // a tag scan was processed
  bool found = false;          // the tag belongs to a Bambuddy spool
  bool assigning = false;      // a location assignment is in flight
  bool assigned = false;       // the last assignment succeeded
  int spool_id = 0;
  int location_id = 0;         // current spool location (0 = no location)
  int pending_location_id = 0; // target while assigning
  uint32_t rgb = 0x808080;
  std::string tag_uid;
  std::string material;
  std::string color_name;
  std::string brand;
  std::string error;
  std::string message;
  uint32_t updated_ms = 0;     // millis() of the last scan/assignment update
};

void shelfApiBegin();
ShelfState shelfApiSnapshot();
ShelfStatus shelfApiStatus();
uint32_t shelfApiGeneration();

// Queue an RFID tag UID lookup (runs on the API task, never blocks the UI).
void shelfApiScanTag(const std::string &uid);

// Assign the currently scanned spool without a location to location_id.
bool shelfApiAssignLocation(int location_id);

// Thread-safe snapshot of the RFID scan/assignment state.
ShelfScanState shelfApiScanState();

// Clear the active scan result / highlight.
void shelfApiClearScan();
