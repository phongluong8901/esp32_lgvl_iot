#include "hw_audio.h"
#include "app_config.h"
#include <Arduino.h>
#include <driver/dac.h>

static uint8_t g_volume_pct = 80;

void audio_init() {
  pinMode(SPEAKER_PIN, OUTPUT);
  digitalWrite(SPEAKER_PIN, LOW);
}

void audio_set_volume(uint8_t percent) {
  if (percent > 100)
    percent = 100;
  g_volume_pct = percent;
}

uint8_t audio_get_volume() {
  return g_volume_pct;
}

void play_beep(uint32_t freq_hz, uint32_t duration_ms, uint8_t volume) {
  if (freq_hz == 0 || duration_ms == 0 || g_volume_pct == 0)
    return;

  uint32_t effective_volume = ((uint32_t)volume * g_volume_pct) / 100;
  if (effective_volume > 135)
    effective_volume = 135;
  if (effective_volume == 0)
    return;

  uint32_t half_period_us = 500000 / freq_hz;
  uint32_t total_cycles = (duration_ms * 1000) / (half_period_us * 2);

  dac_output_enable(DAC_CHAN_1); // GPIO 26
  for (uint32_t i = 0; i < total_cycles; i++) {
    dac_output_voltage(DAC_CHAN_1, (uint8_t)effective_volume);
    delayMicroseconds(half_period_us);
    dac_output_voltage(DAC_CHAN_1, 0);
    delayMicroseconds(half_period_us);
  }
  dac_output_voltage(DAC_CHAN_1, 0);
  dac_output_disable(DAC_CHAN_1);
  pinMode(SPEAKER_PIN, OUTPUT);
  digitalWrite(SPEAKER_PIN, LOW);
}

void play_startup_sound() {
  play_beep(1568, 60, 85);
  delay(25);
  play_beep(2093, 100, 95);
}

void play_temperature_voice(float temp) {
  // 1. Âm báo hiệu trợ lý ảo (Chime C5 - E5 - G5 - C6)
  uint32_t chime[] = {1046, 1318, 1568, 2093};
  for (uint32_t f : chime) {
    play_beep(f, 45, 90);
    delay(10);
  }
  delay(60);

  // 2. Phát âm tần số tương ứng theo số độ đo được (Pitch modulation)
  int t_int = (int)round(temp);
  if (t_int < 0) t_int = 0;
  if (t_int > 60) t_int = 60;

  // Base frequency scaled with actual temperature (ấm -> trầm, nóng -> cao)
  uint32_t temp_freq = 600 + (t_int * 25);
  play_beep(temp_freq, 120, 100);
  delay(40);
  play_beep(temp_freq + 200, 160, 100);
  delay(50);

  // 3. Âm xác nhận hoàn thành
  play_beep(1760, 70, 85);
  delay(15);
  play_beep(2349, 110, 90);
}