/*
 * Functions for WiFi
 */

/**
 * Called from TowerClock setup().
 */
void setupWiFi() {
  WiFi.onEvent(onWiFiEvent);
	WiFi.hostname("Tower-Clock");
	WiFi.mode(WIFI_STA); // Only client, not access point.
	WiFi.begin(); // Reconnect with existing credentials if possible
	WiFi.persistent(true); // Automatically save SSID and password to flash when set.
	WiFi.setAutoReconnect(true);
}

// WARNING: This function is called from a separate FreeRTOS task (thread)!
void onWiFiEvent(arduino_event_t *event) {
  // The event struct is defined in Network/src/NetworkEvents.h and has two members:
  //    arduino_event_id_t event_id - integer ENUM 
  //    arduino_event_info_t event_info - union, actual type depends on the event_id
  // See definitions in .../esp32/include/esp_wifi/include/esp_wifi_types_generic.h

  wifi_config_t conf;
  bool has_psk = false;

  switch (event->event_id) {
    // Ignored events:
    case ARDUINO_EVENT_WIFI_READY:
      break;

    case ARDUINO_EVENT_WIFI_OFF:
    case ARDUINO_EVENT_WIFI_STA_STOP:
   		clearError(ERR_WIFI_NO_SSID);
      clearError(ERR_WIFI_BAD_SSID);
      clearError(ERR_WIFI_NO_PSK);
      clearError(ERR_WIFI_BAD_PSK);
      clearError(ERR_WIFI_CONNECTING);
      setError(ERR_WIFI_DISABLED);
      break;

    case ARDUINO_EVENT_WIFI_STA_START:
      //Serial.println("Event ARDUINO_EVENT_WIFI_STA_START");
      clearError(ERR_WIFI_NO_PSK);
      clearError(ERR_WIFI_BAD_PSK);
      clearError(ERR_WIFI_DISABLED);
      if (esp_wifi_get_config((wifi_interface_t)WIFI_IF_STA, &conf) == ESP_OK) {
        if (conf.sta.ssid[0] == 0) { // No SSID configured
          setError(ERR_WIFI_NO_SSID);
          clearError(ERR_WIFI_BAD_SSID);
          clearError(ERR_WIFI_CONNECTING);
        }
        else {
          Serial.printf("SSID: %s\n", conf.sta.ssid);
          clearError(ERR_WIFI_NO_SSID);
          clearError(ERR_WIFI_BAD_SSID);
          setError(ERR_WIFI_CONNECTING);
        }
      }
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      //Serial.println("Event ARDUINO_EVENT_WIFI_STA_DISCONNECTED");
      if (esp_wifi_get_config((wifi_interface_t)WIFI_IF_STA, &conf) == ESP_OK) {
        has_psk = conf.sta.password[0] != 0;
      }

      clearError(ERR_WIFI_NO_SSID); // We only get ARDUINO_EVENT_WIFI_STA_DISCONNECTED when we have an SSID (I think ...)
      clearError(ERR_WIFI_NO_IP);   // If disconnected, a missing IP is not the problem.

      if (event->event_info.wifi_sta_disconnected.reason == WIFI_REASON_NO_AP_FOUND) {
        setError(ERR_WIFI_BAD_SSID);
        clearError(ERR_WIFI_NO_PSK);
        clearError(ERR_WIFI_BAD_PSK);
        clearError(ERR_WIFI_CONNECTING);
      }
      else if (event->event_info.wifi_sta_disconnected.reason == WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY && ! has_psk) {
        clearError(ERR_WIFI_BAD_SSID);
        setError(ERR_WIFI_NO_PSK);
        clearError(ERR_WIFI_BAD_PSK);
        clearError(ERR_WIFI_CONNECTING);
      }
      else if (event->event_info.wifi_sta_disconnected.reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT && has_psk) {
        clearError(ERR_WIFI_BAD_SSID);
        clearError(ERR_WIFI_NO_PSK);
        setError(ERR_WIFI_BAD_PSK);
        clearError(ERR_WIFI_CONNECTING);
      }
      else if (event->event_info.wifi_sta_disconnected.reason == WIFI_REASON_AUTH_FAIL) {
        // This event seems to disable auto-reconnect. Hrmm...
        WiFi.begin();
      }
      else {
        Serial.printf("ARDUINO_EVENT_WIFI_STA_DISCONNECTED reason=%d\n", event->event_info.wifi_sta_disconnected.reason);
        clearError(ERR_WIFI_BAD_SSID);
        clearError(ERR_WIFI_NO_PSK);
        clearError(ERR_WIFI_BAD_PSK);
        setError(ERR_WIFI_CONNECTING);
      }
      break;

    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      //auto event_info = (wifi_event_sta_connected_t *)&event->event_info;
      Serial.println("Event ARDUINO_EVENT_WIFI_STA_CONNECTED");
   		clearError(ERR_WIFI_NO_SSID);
      clearError(ERR_WIFI_BAD_SSID);
      clearError(ERR_WIFI_NO_PSK);
      clearError(ERR_WIFI_BAD_PSK);
      clearError(ERR_WIFI_CONNECTING);
      setError(ERR_WIFI_NO_IP);
      break;

    case ARDUINO_EVENT_WIFI_STA_AUTHMODE_CHANGE: 
      Serial.println("Authentication mode of access point has changed"); break;
      // wifi_event_sta_authmode_change_t wifi_sta_authmode_change

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.printf("IP address: " IPSTR "\n", IP2STR(&event->event_info.got_ip.ip_info.ip));
      clearError(ERR_WIFI_NO_IP);
      break;

    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
      Serial.println("Event ARDUINO_EVENT_WIFI_STA_LOST_IP");
      setError(ERR_WIFI_NO_IP);
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP6:
      Serial.println("STA IPv6 is preferred");
      // ip_event_got_ip6_t got_ip6
      break;

    default:
      Serial.printf("[WiFi-event] event: %d\n", event->event_id);
      break;
  }
}
