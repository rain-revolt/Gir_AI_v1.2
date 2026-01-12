#ifndef WIFI_MGR_H
#define WIFI_MGR_H

#include <Arduino.h>

void wifi_begin();
void wifi_loop();

// Access saved values
String wifi_get_username();
String wifi_get_api();

#endif
