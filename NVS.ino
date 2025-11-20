// Preferences namespace, max 15 characters.
const char *prefsNamespace = "TowerClock";

// Preference key, max 15 characters.
const char *prefsStateKey = "state";

/**
 * Called from TowerClock setup().
 */
void setupNVS() {
  state.now = 0;
  state.handsPosition = UNKNOWN_HANDS_POSITION;

  // Open the Preferences wrapper using a namespace, R/W mode.
  if ( ! preferences.begin(prefsNamespace, false)) {
    setError(ERR_EEPROM_ACCESS);
    return;
  }

  // Load state from NVS
  size_t length = preferences.getBytes(prefsStateKey, &state, sizeof(state));
  if (length != sizeof(state)) {
    // Not a complete struct was returned.
    Serial.println("Could not read state from NVS.");
    // Make sure we leave sensible default data in the state struct
    state.now = 0;
    state.handsPosition = UNKNOWN_HANDS_POSITION;
    return;
  }
}

bool increaseHandsPositionOneMinute() {
  if (state.handsPosition == UNKNOWN_HANDS_POSITION) {
    return false;
  }
  state.handsPosition++;
  if (state.handsPosition >= (12*60)) {
    state.handsPosition = 0;
  }
  return saveState();
}

bool setHandsPosition(int16_t handsPosition) {
  state.handsPosition = handsPosition;
  return saveState();
}

bool saveState() {
  size_t length = preferences.putBytes(prefsStateKey, &state, sizeof(state));
  return length == sizeof(state);
}

