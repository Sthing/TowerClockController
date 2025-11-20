// We will not fast forward the hands more than this number of hours.
// If real time is further ahead, just wait until time catches up with time indicated by hands.
#define MAX_FAST_FORWARD_HOURS 9

// The Minute Hand needs a few seconds to move forward 360/60 degrees.
#define MIN_TOGGLE_TIME 5000  // [ms] The minimum amount of time that must pass between relay toggles.

unsigned long lastToggleMillis = 0; // When did we last toggle the relays?

/**
 * Called from TowerClock setup().
 */
void setupHands() {
  // Set wanted value before enabling the outputs:
  gpio_set_level(HANDS_EVEN, 1);
  gpio_set_level(HANDS_ODD, 1);
  // Enable outputs
  gpio_set_direction(HANDS_EVEN, GPIO_MODE_OUTPUT);
  gpio_set_direction(HANDS_ODD, GPIO_MODE_OUTPUT);

  if (state.handsPosition == UNKNOWN_HANDS_POSITION) {
    // This sucks!
    setError(ERR_UNKNOWN_HANDS);
    return;
  }
}

/**
 * Called from TowerClock loop().
 */
void handleHands() {
  int16_t minuteDiff;
  bool moveHands = false;
  char handsAre;

  if (state.handsPosition == UNKNOWN_HANDS_POSITION) {
    return; // Yikes - nothing to do about it.
  }
  if (hasError(ERR_UNKNOWN_HANDS)) {
    // Clear the error flag - someone told us the hands position. Thanks.
    clearError(ERR_UNKNOWN_HANDS);
  }

  // If we rebooted and still have no NTP
  if (hasError(ERR_UNKNOWN_TIME)) {
    return; // XXX Det kan vi nok gøre bedre - måske bare rykke et minut hver 60 sekunder....
  }

  // Are we allowed to move the hands again?
  if (loopMillis - lastToggleMillis < MIN_TOGGLE_TIME) {
    // No - not enough time has passed, so we are not allowed to do it.
    return;
  }
  // Yes - enough time has passed, so we are allowed to do it.
  // But should we move the hands one minute forward?
  minuteDiff = (localTime.tm_hour * 60 + localTime.tm_min) % (12*60) - state.handsPosition;
  if (minuteDiff > 0) { // The RTC is ahead of clock hands.
    handsAre = 'b'; // behind XXXX
    // If the hands are less than MAX_FAST_FORWARD_HOURS behind RTC, move forward.
    if (minuteDiff <= MAX_FAST_FORWARD_HOURS * 60) {
      moveHands = true;
    }    
  }
  else if (minuteDiff < 0) { // The clock hands are ahead of RTC - or midnight roll over.
    handsAre = 'a'; // ahead
    // If the hands are more than 12-MAX_FAST_FORWARD_HOURS ahead of RTC, move forward
    if (minuteDiff * -1 > (12-MAX_FAST_FORWARD_HOURS) * 60) {
      moveHands = true;
    }    
  }
  if (moveHands) {
    debugChar(handsAre);
    debugChar('M');
    // Update EEPROM first
    if (increaseHandsPositionOneMinute()) { // Only move hands ahead if we can track it.
      setRelayOutputs();
    }
    else {
      // XXX somehow tell UI about the error
      // We did not move the hands, but back off like we did
      lastToggleMillis = loopMillis;
    }
  }  
}

void setRelayOutputs() {
  bool minuteIsEqual = state.handsPosition % 2 == 0;
  // The outputs are "active low". Turn off before turning on.
  if (minuteIsEqual) {
    gpio_set_level(HANDS_ODD, 1);
    gpio_set_level(HANDS_EVEN, 0);
  }
  else {
    gpio_set_level(HANDS_EVEN, 1);
    gpio_set_level(HANDS_ODD, 0);
  }
  lastToggleMillis = loopMillis;
}

void debugChar(char c) {
  if (debug) {
    Serial.print(c);
  }
}
