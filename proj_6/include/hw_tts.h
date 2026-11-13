#ifndef HW_TTS_H
#define HW_TTS_H

void tts_init();
void tts_speak_temperature(float temp);
void tts_loop();
bool tts_is_speaking();

#endif // HW_TTS_H

