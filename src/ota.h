#pragma once

#include <stdint.h>
#include <string>

struct OtaState {
  bool busy = false;
  bool checked = false;
  bool update_available = false;
  int percent = 0;
  std::string current_version;
  std::string latest_version;
  std::string status;
  std::string release_url;
};

// Initialise the OTA state (call once from setup()).
void otaBegin();

// Start an asynchronous GitHub release check / update. Returns false if busy.
bool otaStartCheck();
bool otaStartUpdate();

// Thread-safe snapshot of the current OTA state.
OtaState otaSnapshot();
