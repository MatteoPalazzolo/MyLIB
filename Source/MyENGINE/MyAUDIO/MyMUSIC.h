#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
	uint8_t midi_note;
	uint8_t duration;
} MyMUSIC_chunk_t;

typedef struct {
    uint32_t song_len;
    uint16_t song_bpm;
    const MyMUSIC_chunk_t *song;
} MyMUSIC_song_t;

uint16_t MyMUSIC_midi_to_freq(uint16_t midi_note);

void MyMUSIC_init(void);
void MyMUSIC_stop(void);
bool MyMUSIC_is_playing(void);
void MyMUSIC_play(const MyMUSIC_chunk_t *song_start, uint32_t song_len, uint16_t bpm, bool loop);
void MyMUSIC_play_song(const MyMUSIC_song_t *song, uint8_t bpm_scaler, bool loop);

