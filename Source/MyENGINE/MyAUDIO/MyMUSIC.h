#pragma once
#include <stdint.h>

typedef enum : uint16_t {
    NOTE_PAUSA    = 0,
    NOTE_DO4      = 262,
    NOTE_DOD4     = 277,
    NOTE_RE4      = 294,
    NOTE_RED4     = 311,
    NOTE_MI4      = 330,
    NOTE_FA4      = 349,
    NOTE_FAD4     = 370,
    NOTE_SOL4     = 392,
    NOTE_SOLD4    = 415,
    NOTE_LA4      = 440,
    NOTE_LAD4     = 466,
    NOTE_SI4      = 494,
} MyMUSIC_notes_t;

void MyMUSIC_init(void);
void MyMUSIC_play_note(MyMUSIC_notes_t freq, uint32_t time_ms);