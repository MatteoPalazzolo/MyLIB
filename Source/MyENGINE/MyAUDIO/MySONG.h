#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
	uint8_t midi_note;
	uint8_t duration;
} MySONG_chunk_t;

typedef struct {
    uint32_t song_len;
    uint16_t song_bpm;
    const MySONG_chunk_t *song;
} MySONG_song_t;

uint16_t MySONG_midi_to_freq(uint16_t midi_note);

void MySONG_init(void);
void MySONG_stop(void);
bool MySONG_is_playing(void);
void MySONG_play(const MySONG_chunk_t *song_start, uint32_t song_len, uint16_t bpm, bool loop);
void MySONG_play_song(const MySONG_song_t *song, bool loop);

