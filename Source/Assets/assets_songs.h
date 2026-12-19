#pragma once
#include <stdint.h>
#include "MySONG.h"

typedef struct {
    uint32_t song_len;
    uint16_t song_bpm;
    const MySONG_chunk_t *song;
} assets_song_t;

extern const assets_song_t my_rabbies_ronnies;
extern const assets_song_t songtitle_ode_to_joy;
extern const assets_song_t songtitle_super_mario;