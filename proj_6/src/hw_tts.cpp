#include "hw_tts.h"
#include "app_config.h"
#include "hw_audio.h"
#include <Arduino.h>
#include <AudioFileSourcePROGMEM.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <driver/dac.h>
#include <esp_timer.h>
#include <vector>

#define PCM_MAX_BYTES 30000 // ~2.5 giây ở 12kHz (nhỏ gọn, không bao giờ tràn RAM)

class AudioOutputBufferPCM : public AudioOutput {
public:
  uint8_t *pcm = nullptr;
  size_t pcm_len = 0;
  size_t pcm_cap = 0;
  int in_rate = 24000;
  int out_rate = 12000;
  int chans = 1;
  int32_t gain_q8 = 64;
  bool downsample = false;
  int32_t prev_s = 0;
  bool has_prev = false;

  ~AudioOutputBufferPCM() override {
    if (pcm) {
      free(pcm);
      pcm = nullptr;
    }
  }

  bool SetRate(int hz) override {
    if (hz > 0) {
      in_rate = hz;
      if (in_rate >= 20000) {
        downsample = true;
        out_rate = in_rate / 2; // 24kHz -> 12kHz (lọc mượt + tiết kiệm 50% RAM)
      } else {
        downsample = false;
        out_rate = in_rate;
      }
    }
    return true;
  }
  bool SetBitsPerSample(int bits) override { return true; }
  bool SetChannels(int chan) override {
    if (chan == 1 || chan == 2) chans = chan;
    return true;
  }
  bool SetGain(float f) override {
    if (f < 0.0f) f = 0.0f;
    if (f > 2.0f) f = 2.0f;
    gain_q8 = (int32_t)(f * 256.0f);
    return true;
  }
  bool begin() override {
    if (!pcm) {
      pcm = (uint8_t *)malloc(PCM_MAX_BYTES);
    }
    pcm_len = 0;
    pcm_cap = pcm ? PCM_MAX_BYTES : 0;
    has_prev = false;
    return (pcm != nullptr);
  }
  bool ConsumeSample(int16_t sample[2]) override {
    if (!pcm || pcm_len >= pcm_cap) return true;

    int32_t s = (chans == 2) ? (((int32_t)sample[0] + (int32_t)sample[1]) / 2)
                             : (int32_t)sample[0];
    if (downsample) {
      if (!has_prev) {
        prev_s = s;
        has_prev = true;
        return true;
      }
      s = (prev_s + s) / 2; // Trung bình cộng 2 mẫu giúp lọc bỏ nhiễu cao tần
      has_prev = false;
    }

    s = (s * gain_q8) >> 8;
    int32_t val = (s >> 8) + 128;
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    pcm[pcm_len++] = (uint8_t)val;
    return true;
  }
  bool stop() override { return true; }
};

static bool is_speaking = false;

void tts_init() {}

bool tts_is_speaking() { return is_speaking; }

static String url_encode(const String &str) {
  String encoded = "";
  for (size_t i = 0; i < str.length(); i++) {
    uint8_t c = (uint8_t)str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += (char)c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", c);
      encoded += buf;
    }
  }
  return encoded;
}

static String number_to_vietnamese(int n) {
  const char *digits[] = {"không", "một", "hai",  "ba",   "bốn",
                          "năm",   "sáu", "bảy",  "tám",  "chín"};
  if (n < 0) return String(n);
  if (n < 10) return digits[n];
  if (n == 10) return "mười";
  if (n < 20) {
    if (n == 15) return "mười lăm";
    return "mười " + String(digits[n % 10]);
  }
  if (n < 100) {
    int tens = n / 10;
    int units = n % 10;
    String res = String(digits[tens]) + " mươi";
    if (units == 1) res += " mốt";
    else if (units == 4) res += " tư";
    else if (units == 5) res += " lăm";
    else if (units > 0) res += " " + String(digits[units]);
    return res;
  }
  return String(n);
}

void tts_speak_temperature(float temp) {
  if (is_speaking) {
    Serial.println("[TTS] Dang noi, xin cho!");
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[TTS] WiFi chua ket noi!");
    return;
  }

  is_speaking = true;

  int t_int = (int)temp;
  int t_dec = (int)(round(temp * 10.0f)) % 10;

  const char *dec_words[] = {"không", "một", "hai", "ba", "bốn",
                             "năm",   "sáu", "bảy", "tám", "chín"};

  String text = "Nhiệt độ " + number_to_vietnamese(t_int);
  if (t_dec > 0) {
    text += " phẩy " + String(dec_words[t_dec]);
  }
  text += " độ";

  String url = "https://translate.google.com/translate_tts?ie=UTF-8&q=" +
               url_encode(text) + "&tl=vi&client=tw-ob";
  Serial.printf("\n[TTS] Doc cau: \"%s\" (FreeHeap: %u)\n", text.c_str(),
                ESP.getFreeHeap());

  std::vector<uint8_t> mp3_buffer;
  {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(6);

    HTTPClient https;
    if (!https.begin(client, url)) {
      Serial.println("[TTS] Ket noi HTTPS that bai!");
      is_speaking = false;
      return;
    }

    https.setUserAgent("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");
    https.addHeader("Referer", "https://translate.google.com/");
    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {
      int len = https.getSize();
      WiFiClient *stream = https.getStreamPtr();
      if (len > 0 && len < 20000) mp3_buffer.reserve(len);

      uint8_t buff[512];
      uint32_t start_t = millis();
      while (https.connected() && (len > 0 || len == -1)) {
        if (millis() - start_t > 4500) break;
        size_t size = stream->available();
        if (size) {
          int c = stream->readBytes(buff, (size > sizeof(buff)) ? sizeof(buff) : size);
          if (mp3_buffer.size() + c <= 20000) {
            mp3_buffer.insert(mp3_buffer.end(), buff, buff + c);
          }
          if (len > 0) len -= c;
        }
        delay(1);
      }
    } else {
      Serial.printf("[TTS] Loi HTTP: %d\n", httpCode);
    }
    https.end();
    client.stop();
  }

  if (mp3_buffer.size() <= 500) {
    mp3_buffer.clear();
    mp3_buffer.shrink_to_fit();
    is_speaking = false;
    return;
  }

  Serial.printf("[TTS] Da tai %u bytes MP3 (MaxAlloc: %u). Dang giai ma...\n",
                mp3_buffer.size(), ESP.getMaxAllocHeap());

  AudioOutputBufferPCM *pcm_out = new AudioOutputBufferPCM();
  float vol = (float)audio_get_volume() / 100.0f;
  if (vol <= 0.05f) vol = 0.5f;
  pcm_out->SetGain(vol * 0.25f);

  AudioFileSourcePROGMEM *audio_file =
      new AudioFileSourcePROGMEM(mp3_buffer.data(), mp3_buffer.size());
  AudioGeneratorMP3 *mp3_gen = new AudioGeneratorMP3();

  if (mp3_gen->begin(audio_file, pcm_out)) {
    while (mp3_gen->isRunning()) {
      if (!mp3_gen->loop()) {
        mp3_gen->stop();
        break;
      }
      yield();
    }
  } else {
    Serial.println("[TTS] Khong du RAM de giai ma MP3!");
  }

  delete mp3_gen;
  delete audio_file;
  mp3_buffer.clear();
  mp3_buffer.shrink_to_fit();

  size_t total = pcm_out->pcm_len;
  int rate = pcm_out->out_rate;
  Serial.printf("[TTS] Giai ma xong %u mau (%d Hz). Dang phat...\n", total, rate);

  if (total > 0 && rate > 0 && pcm_out->pcm) {
    dac_output_enable(DAC_CHAN_1);
    for (int v = 0; v <= 128; v += 4) {
      dac_output_voltage(DAC_CHAN_1, (uint8_t)v);
      delayMicroseconds(80);
    }

    const uint8_t *data = pcm_out->pcm;
    int64_t start_us = esp_timer_get_time();

    for (size_t i = 0; i < total; i++) {
      dac_output_voltage(DAC_CHAN_1, data[i]);
      int64_t target_us = start_us + (((int64_t)(i + 1) * 1000000LL) / rate);
      int64_t now = esp_timer_get_time();
      if (now < target_us) {
        delayMicroseconds((uint32_t)(target_us - now));
      }
      if ((i & 0x3FF) == 0) {
        yield();
      }
    }

    for (int v = 128; v >= 0; v -= 4) {
      dac_output_voltage(DAC_CHAN_1, (uint8_t)v);
      delayMicroseconds(80);
    }
    dac_output_disable(DAC_CHAN_1);
  }

  delete pcm_out;
  pinMode(SPEAKER_PIN, OUTPUT);
  digitalWrite(SPEAKER_PIN, LOW);
  is_speaking = false;
  Serial.println("[TTS] Phat hoan tat!");
}

void tts_loop() {}
