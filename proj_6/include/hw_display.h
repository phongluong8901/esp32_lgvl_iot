#ifndef HW_DISPLAY_H
#define HW_DISPLAY_H

#include <lvgl.h>

void display_init();
void display_set_backlight(int percent);
int display_get_backlight();

#endif // HW_DISPLAY_H