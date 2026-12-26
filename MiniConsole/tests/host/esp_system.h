#pragma once
inline uint32_t esp_random(){return 42;}

enum esp_reset_reason_t { ESP_RST_POWERON, ESP_RST_SW, ESP_RST_DEEPSLEEP };
inline esp_reset_reason_t simulatedResetReason = ESP_RST_POWERON;
inline esp_reset_reason_t esp_reset_reason() { return simulatedResetReason; }
