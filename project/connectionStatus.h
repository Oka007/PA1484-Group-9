#pragma once

#include <WiFi.h>



int get_wifi_strength();
void update_wifi_display(int strength);
void update_api_display(bool connected);