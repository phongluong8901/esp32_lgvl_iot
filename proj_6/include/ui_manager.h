#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <lvgl.h>

// Screens
extern lv_obj_t *scr_launcher;
extern lv_obj_t *scr_settings;
extern lv_obj_t *scr_smarthome;
extern lv_obj_t *scr_wifi;

// Navigation callbacks
void go_launcher(lv_event_t *e);
void go_settings(lv_event_t *e);
void go_smarthome(lv_event_t *e);
void go_wifi(lv_event_t *e);

// Shared UI helpers
lv_obj_t *make_icon_btn(lv_obj_t *parent, const char *symbol, const char *name,
                        lv_color_t bg, lv_event_cb_t cb, int x, int y);
lv_obj_t *make_back_btn(lv_obj_t *parent);
void style_dark_card(lv_obj_t *o);

// Lifecycle
void ui_init_all();
void ui_update_periodic();

// Screen creators
void create_launcher();
void create_settings();
void create_smarthome();
void create_wifi();

// Updaters
void update_launcher_status();
void update_smarthome_sensor();

// Remote controls / states
bool smarthome_get_state(int dev);
void smarthome_set_state(int dev, bool state);
void wifi_auto_connect();

#endif // UI_MANAGER_H