#ifndef HW_AUDIO_H
#define HW_AUDIO_H

#include <stdint.h>

void audio_init();
void audio_set_volume(uint8_t percent);
uint8_t audio_get_volume();
void play_beep(uint32_t freq_hz, uint32_t duration_ms, uint8_t volume = 95);
void play_startup_sound();
void play_temperature_voice(float temp);

#endif // HW_AUDIO_H