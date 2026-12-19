#include "assets_songs.h"
#include "MySONG.h"

static const MySONG_chunk_t my_rabbies_ronnies_notes[] = {
    {62, 2},
    {67, 2},
    {72, 4},
    {81, 2},
    {76, 2},
    {53, 2},
    {64, 1},
    {65, 1},
    {69, 1},
    {71, 1},
    {68, 16}
};

const assets_song_t my_rabbies_ronnies = {
    .song_len = sizeof(my_rabbies_ronnies_notes) / sizeof(my_rabbies_ronnies_notes[0]),
    .song_bpm = 120,
    .song     = my_rabbies_ronnies_notes
};

static const MySONG_chunk_t ode_to_joy_notes[] = {
    /* Battuta 1: Mi2 Mi2 Fa2 Sol2 */
    {40, 2}, {40, 2}, {41, 2}, {43, 2},
    /* Battuta 2: Sol2 Fa2 Mi2 Re2 */
    {43, 2}, {41, 2}, {40, 2}, {38, 2},
    /* Battuta 3: Do2 Do2 Re2 Mi2 */
    {36, 2}, {36, 2}, {38, 2}, {40, 2},
    /* Battuta 4: Mi2. Re2 Re2 */
    {40, 3}, {38, 1}, {38, 4},

    /* Battuta 5: Mi2 Mi2 Fa2 Sol2 */
    {40, 2}, {40, 2}, {41, 2}, {43, 2},
    /* Battuta 6: Sol2 Fa2 Mi2 Re2 */
    {43, 2}, {41, 2}, {40, 2}, {38, 2},
    /* Battuta 7: Do2 Do2 Re2 Mi2 */
    {36, 2}, {36, 2}, {38, 2}, {40, 2},
    /* Battuta 8: Re2. Do2 Do2 */
    {38, 3}, {36, 1}, {36, 4}
};

const assets_song_t songtitle_ode_to_joy = {
    .song_len = sizeof(ode_to_joy_notes) / sizeof(ode_to_joy_notes[0]),
    .song_bpm = 110,
    .song     = ode_to_joy_notes
};

static const MySONG_chunk_t super_mario_notes[] = {
    /* Intro: Mi Mi - Mi - Do Mi - | Sol - - - Sol(basso) - - - */
    {64, 1}, {64, 1}, {0, 1}, {64, 1}, {0, 1}, {60, 1}, {64, 1}, {0, 1},
    {67, 1}, {0, 3}, {55, 1}, {0, 3},

    /* Tema A (prima frase): Do - - Sol - - Mi - */
    {60, 1}, {0, 2}, {55, 1}, {0, 2}, {52, 1}, {0, 1},
    /* - La - Si - Sib La - */
    {0, 1}, {57, 1}, {0, 1}, {59, 1}, {0, 1}, {58, 1}, {57, 1}, {0, 1},

    /* Tema A (risposta): Sol Mi Sol La - Fa Sol - Mi - Do Re Si - */
    {55, 1}, {64, 1}, {67, 1}, {69, 1}, {0, 1}, {65, 1}, {67, 1}, {0, 1},
    {64, 1}, {0, 1}, {60, 1}, {62, 1}, {59, 1}, {0, 2},

    /* Ripetizione Tema A */
    {60, 1}, {0, 2}, {55, 1}, {0, 2}, {52, 1}, {0, 1},
    {0, 1}, {57, 1}, {0, 1}, {59, 1}, {0, 1}, {58, 1}, {57, 1}, {0, 1},
    {55, 1}, {64, 1}, {67, 1}, {69, 1}, {0, 1}, {65, 1}, {67, 1}, {0, 1},
    {64, 1}, {0, 1}, {60, 1}, {62, 1}, {59, 1}, {0, 2}
};

const assets_song_t songtitle_super_mario = {
    .song_len = sizeof(super_mario_notes) / sizeof(super_mario_notes[0]),
    .song_bpm = 100,
    .song     = super_mario_notes
};