#pragma once
enum esp_reset_reason_t { ESP_RST_POWERON, ESP_RST_BROWNOUT, ESP_RST_PANIC };
inline esp_reset_reason_t esp_reset_reason(){ return ESP_RST_POWERON; }
