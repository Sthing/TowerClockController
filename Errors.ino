const char ERR_STRING_NONE[]            = "Ingen fejl. Det er nok en fejl.";
const char ERR_STRING_EEPROM_ACCESS[]   = "Fejl ved tilgang til EEPROM.";
const char ERR_STRING_UNKNOWN_TIME[]    = "Uret er ikke indstillet.";
const char ERR_STRING_UNKNOWN_HANDS[]   = "Visernes position er ikke kendt.";
const char ERR_STRING_WIFI_NO_SSID[]    = "Der er ikke valgt et WiFi SSID.";
const char ERR_STRING_WIFI_BAD_SSID[]   = "Valgt WiFi SSID ikke tilgængeligt.";
const char ERR_STRING_WIFI_NO_PSK[]     = "Der er ikke indtastet et WiFi PSK.";
const char ERR_STRING_WIFI_BAD_PSK[]    = "Forkert WiFi PSK indtastet.";
const char ERR_STRING_WIFI_CONNECTING[] = "Ikke forbundet til WiFi.";
const char ERR_STRING_WIFI_NO_IP[]      = "Ingen IP-adresse tildelt.";
const char ERR_STRING_WIFI_DISABLED[]   = "WiFi slukket";
const char ERR_STRING_NTP_UNREACHABLE[] = "NTP-server svarer ikke.";

const char* getErrorString(errorCode error) {
  switch (error) {
    case ERR_NONE:            return ERR_STRING_NONE;
    case ERR_EEPROM_ACCESS:   return ERR_STRING_EEPROM_ACCESS;
    case ERR_UNKNOWN_TIME:    return ERR_STRING_UNKNOWN_TIME;
    case ERR_UNKNOWN_HANDS:   return ERR_STRING_UNKNOWN_HANDS;
    case ERR_WIFI_NO_SSID:    return ERR_STRING_WIFI_NO_SSID;
    case ERR_WIFI_BAD_SSID:   return ERR_STRING_WIFI_BAD_SSID;
    case ERR_WIFI_NO_PSK:     return ERR_STRING_WIFI_NO_PSK;
    case ERR_WIFI_BAD_PSK:    return ERR_STRING_WIFI_BAD_PSK;
    case ERR_WIFI_CONNECTING: return ERR_STRING_WIFI_CONNECTING;
    case ERR_WIFI_NO_IP:      return ERR_STRING_WIFI_NO_IP;
    case ERR_WIFI_DISABLED:   return ERR_STRING_WIFI_DISABLED;
    case ERR_NTP_UNREACHABLE: return ERR_STRING_NTP_UNREACHABLE;
    default:                  return NULL;
  }
}

uint8_t countErrors() {
	uint8_t count = 0;
	uint32_t bit = 1;
	while (bit) {
		if (errors & bit) {
			count++;
		}
		bit <<= 1;
	}
	return count;
}

bool hasError(errorCode error) {
	return (errors & error) == error;
}

void setError(errorCode error) {
	if (hasError(error)) {
		return; // Already set
	}
  const char* errorText = getErrorString(error);
  if (errorText) {
    Serial.printf("setError: %s\n", errorText);
  }
	errors |= error;
	errorCount = countErrors();
}

void clearError(errorCode error) {
	if (hasError(error) == false)	{
		return; // Already cleared
	}
  const char* errorText = getErrorString(error);
  if (errorText) {
    Serial.printf("clearError: %s\n", errorText);
  }
	errors &= ~error;
	errorCount = countErrors();
}
