#pragma once
#include <Arduino.h>
#include "sd_logger.h"   // Reuses the LogEntry struct

bool wifi_connect();
void wifi_disconnect();
bool wifi_upload_entry(const LogEntry& entry);
bool wifi_is_connected();
