#ifndef HW_SENSOR_H
#define HW_SENSOR_H

#include <stdbool.h>

struct SensorData {
  float temperature;
  float humidity;
  bool valid;
};

void sensor_init();
SensorData sensor_read();
bool sensor_is_connected();

#endif // HW_SENSOR_H