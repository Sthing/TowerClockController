// TimeZone rule for Europe/Copenhagen including daylight adjustment rules
// Format described at https://www.gnu.org/software/libc/manual/html_node/TZ-Variable.html
const char *timeZone = "CET-1CEST,M3.5.0,M10.5.0/3";

/**
 * Called from TowerClock setup().
 */
void setupTime() {
  // Initially we do NOT know what time it is.
  setError(ERR_UNKNOWN_TIME);

  // Register a callback function for when time is synced.
  sntp_set_time_sync_notification_cb(timeavailable);

  // Register server, time zone and daylight savings time rules.
  configTzTime(timeZone, ntpServer1);
}

// Callback function (gets called when time adjusts via SNTP)
void timeavailable(struct timeval *t) {
  Serial.println("NTP time received.");
  clearError(ERR_UNKNOWN_TIME);
  clearError(ERR_NTP_UNREACHABLE);
}

/**
 * Called from TowerClock loop().
 */
void handleTime() {
  static time_t lastNow = 0;

  // Update global variable loopMillis
  loopMillis = millis();
  
  // Get time from system
  time(&state.now);
  if (state.now == lastNow) {
    return;
  }
  lastNow = state.now;
  
  // Did we get a response from the NTP server last three times we asked?
  uint8_t reachability = esp_sntp_getreachability(0);
  if (reachability & 0x07) {
    clearError(ERR_NTP_UNREACHABLE);
  }
  else {
    setError(ERR_NTP_UNREACHABLE);
  }

  // Convert to local time in the struct localTime
  localtime_r(&state.now, &localTime);
  
  // Tell display code to redraw time
  redrawTime();
}