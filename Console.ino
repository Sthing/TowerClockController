#include <esp_wifi.h>

char receiveBuffer[120];
char latestChar;
byte receiveCount = 0;

/**
 * Called from TowerClock setup().
 */
void setupConsole() {
	// Debug to serial port (and thus USB)
	Serial.begin(115200, SERIAL_8N1);
	Serial.setDebugOutput(true);
	delay(1000);
	Serial.print("\n\nTower Clock Controller v" TOWER_CLOCK_VERSION ".\n\n");
  printSystemInfo();
 	Serial.println("Booting...");
}

void handleConsole() {
  if ( ! Serial.available()) {
    return;
  }
  latestChar = Serial.read();
  if (latestChar == 0x0D) { // Ignore CR
    return;
  }
  receiveBuffer[receiveCount++] = latestChar;
  if (latestChar != 0xA) { // LF
    if (receiveCount == sizeof(receiveBuffer)) {
      Serial.println("Input too long, flushing...");
      receiveCount = 0;
      while (Serial.available()) {
        Serial.read();
      }
    }
    return;
  }
  // OK, we got a newline.
  if (receiveCount == 1) {
    // All we got was a newline. Respond with current status, date and time.
    Serial.println("Thing's Tower Clock Controller.");
    if (countErrors() == 0) {
      Serial.println("Errors: None");
    }
    else {
      Serial.println("Errors:");
    	uint32_t bit = 1;
    	while (bit) {
		    if (hasError(static_cast<errorCode>(bit))) {
          Serial.printf("  %s\n", getErrorString(static_cast<errorCode>(bit)));
	    	}
	    	bit <<= 1;
    	}
    }

    char timeZoneName[5]; // CEST\0
    strftime(timeZoneName, sizeof(timeZoneName), "%Z", &localTime);
    Serial.printf("RTC:    %04d-%02d-%02d %02d:%02d:%02d %s\n",
      localTime.tm_year + 1900, localTime.tm_mon + 1, localTime.tm_mday,
      localTime.tm_hour, localTime.tm_min, localTime.tm_sec,
      &timeZoneName
    );

    if (state.handsPosition != UNKNOWN_HANDS_POSITION) {
      Serial.printf("Hands:  %02d:%02d\n", state.handsPosition / 60, state.handsPosition % 60 );
    }

    wifi_config_t conf;
    if (esp_wifi_get_config((wifi_interface_t)WIFI_IF_STA, &conf) == ESP_OK) {
      Serial.printf("SSID:   %s\n", conf.sta.ssid);
    }

    Serial.printf("NTP:    %s\n", ntpServer1);
  }
  else if (memcmp(receiveBuffer, "HELP\n", 5) == 0) {
    Serial.println("Welcome to Thing's Tower Clock Controller.");
    Serial.println("Terminate lines with LF");
    Serial.println("Send an empty line to receive the current status.");
    Serial.println("Send WiFi <SSID> <Password> to select new network. Example: 'WiFi Familien\\ Thing JesusLever'");
    Serial.println("Send WD to disable WiFi and forget credentials.");
    Serial.println("Send h=HH:MM to report position of clock hands.");
    Serial.println("Send D to toggle debug.");
    Serial.println("Send R to restart.");
  }
  else if (receiveCount == 8 && memcmp(receiveBuffer, "h=", 2) == 0) {
    getHandsFromSerial();
  }
  else if (memcmp(receiveBuffer, "D\n", 2) == 0) {
    debug = !debug;
    Serial.print("Debug is now ");
    Serial.println(debug ? "enabled." : "disabled.");
  }
  else if (memcmp(receiveBuffer, "R\n", 2) == 0) {
    Serial.println("Will restart in 1 second.");
    delay(1000);
    esp_restart();
  }
  else if (memcmp(receiveBuffer, "WiFi ", 5) == 0) {
    getWiFiDataFromSerial();
  }
  else if (memcmp(receiveBuffer, "WD\n", 3) == 0) {
    Serial.println("WiFi.disconnect()");
    WiFi.disconnect(true, true);
  }
  else {
    Serial.println("Unknown command. Ignored.");
    for (byte i = 0; i < receiveCount; i++) {
      Serial.print(receiveBuffer[i]);
      Serial.print(' ');
      Serial.println(receiveBuffer[i], DEC);
    }
  }
  receiveCount = 0; // Reset buffer
} // End handleConsole()

// Receives current hand position and updates NVS.
void getHandsFromSerial() {
  // Required format in receiveBuffer: h=HH:MM
  byte hour, minute;
  if (receiveBuffer[0] != 'h'
      || receiveBuffer[1] != '='
      || receiveBuffer[4] != ':') {
     Serial.println("Bad format.");
     return; 
  }
  hour   = 10 * (receiveBuffer[2] - '0') + receiveBuffer[3] - '0';
  minute = 10 * (receiveBuffer[5] - '0') + receiveBuffer[6] - '0';

  if (hour > 23 || minute > 59) {
     Serial.println("Bad time. Max 23:59.");
     return; 
  }
  Serial.println("OK");

  // Save new value and persist to NVS.
  setHandsPosition((60 * hour + minute) % (12*60));
  
  // Tell display code to redraw time
  redrawTime();
}

void getWiFiDataFromSerial() {
  // Required format in receiveBuffer: "WiFi <SSID> <Password>".
  // Examples
  //    WiFi Guest-LAN public
  //    WiFi SSID\ with\ spaces Secret
  char ssid[33]; // 32 chars + \0
  char psk[64];  // 63 chars + \0
  memset(&ssid, 0, sizeof(ssid));
  memset(&psk, 0, sizeof(psk));
    
  uint8_t lastIndex = receiveCount - 2;
  uint8_t targetIndex = 0;
  bool ssidDone = false;
  for (uint8_t i = 5; i <= lastIndex; i++) {
    if (receiveBuffer[i] == ' ') { // Space is our argument separator
      if (ssidDone) {
        Serial.println("Syntax error.");
        return;
      }
      ssidDone = true;
      targetIndex = 0;
      continue;
    }

    if (receiveBuffer[i] == '\\') { // Backslash is our escape character
      i++;
      if (i > lastIndex) {
        Serial.println("Bad escape.");
        return;
      }
      // Continue to escaped char
    }

    if (ssidDone) { // Add to PSK
      psk[targetIndex] = receiveBuffer[i];
      if (targetIndex > (sizeof(psk) - 2)) {
        Serial.println("PSK too long.");
        return;
      }
    }
    else { // Add to SSID
      ssid[targetIndex] = receiveBuffer[i];
      if (targetIndex > (sizeof(ssid) - 2)) {
        Serial.println("SSID too long.");
        return;
      }
    }
    targetIndex++;
  }

  WiFi.begin((const char*)&ssid, (const char*)&psk);
}
