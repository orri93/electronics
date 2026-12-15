#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { DISPLAY_DASHES = -1, DISPLAY_ON = -2, DISPLAY_OFF = -3, SOUND_COUNT = 3 };

void board_init(void);
void board_display(int index, int value, int width, bool colon, int brightness);
int board_encoder_delta(void);
int board_button_presses(void);
void board_led(uint32_t now_ms, bool online, bool connecting, bool fault);
void board_audio_start(uint32_t now_ms);
bool board_audio_stop(void); // Returns true if the alarm was sounding.
void board_audio_update(uint32_t now_ms, int sound);
