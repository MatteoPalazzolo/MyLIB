#include "MySONG.h"
#include "MySYNTH.h"
#include "MyTIMER.h"

// MIDI NOTES
#define MIDI_MAX 127

// Frequenze in Hz arrotondate per tutte le 128 note MIDI (C-1 a G9)
static const uint16_t midi_to_hz[128] = {
       0,     9,     9,    10,    10,    11,    12,    12,    13,    14,    15,    15, //   0-11  (C-1 - B-1, 0 = pausa)
      16,    17,    18,    19,    21,    22,    23,    24,    26,    28,    29,    31, //  12-23  (C0  - B0)
      33,    35,    37,    39,    41,    44,    46,    49,    52,    55,    58,    62, //  24-35  (C1  - B1)
      65,    69,    73,    78,    82,    87,    92,    98,   104,   110,   117,   123, //  36-47  (C2  - B2)
     131,   139,   147,   156,   165,   175,   185,   196,   208,   220,   233,   247, //  48-59  (C3  - B3)
     262,   277,   294,   311,   330,   349,   370,   392,   415,   440,   466,   494, //  60-71  (C4  - B4)
     523,   554,   587,   622,   659,   698,   740,   784,   831,   880,   932,   988, //  72-83  (C5  - B5)
    1047,  1109,  1175,  1245,  1319,  1397,  1480,  1568,  1661,  1760,  1865,  1976, //  84-95  (C6  - B6)
    2093,  2217,  2349,  2489,  2637,  2794,  2960,  3136,  3322,  3520,  3729,  3951, //  96-107 (C7  - B7)
    4186,  4435,  4699,  4978,  5274,  5588,  5920,  6272,  6645,  7040,  7459,  7902, // 108-119 (C8  - B8)
    8372,  8870,  9397,  9956, 10548, 11175, 11840, 12544                             // 120-127 (C9  - G9)
};

uint16_t MySYNTH_midi_to_freq(uint16_t midi_note) {
    if (midi_note == 0 || midi_note > MIDI_MAX) {
        return 0; // Pausa o fuori range
    }
    return midi_to_hz[midi_note];
}

static MyTIMER_handle_t *s_timer = NULL;
static volatile bool s_playing = false;

static const MySONG_chunk_t *s_song = NULL;
static volatile uint32_t s_len = 0;
static volatile bool s_loop = false;
static volatile uint32_t s_index = 0;
static volatile uint32_t s_unit_ms = 250;

static bool initialized = false;

void MySONG_init(void) {
    if (initialized) return;
    MySYNTH_init();
    initialized = true;
}

static void play_current_note(void) {
    MySONG_chunk_t note = s_song[s_index];
	uint32_t duration_ms = (uint32_t)note.duration * s_unit_ms;
    if (duration_ms == 0) {
        duration_ms = 1;
    }

    uint16_t freq = MySYNTH_midi_to_freq(note.midi_note);
    if (freq == 0) {
        MySYNTH_play_note(0, 0);
    } else {
        MySYNTH_play_note(freq, duration_ms);
    }

    MyTIMER_init_match(s_timer, INTERRUPT_0, duration_ms, STOP_AFTER | GENERATE_INTERRUPT);
    MyTIMER_start(s_timer);
}

static void music_callback(struct timer_ctx *timer, MyTIMER_match_id_t match_id) {
    (void)timer;
    (void)match_id;

    if (!s_playing || s_song == NULL) return;

    s_index++;
    if (s_index >= s_len) {
        if (s_loop) {
            s_index = 0;
        } else {
            s_playing = false;
            MySYNTH_play_note(0, 0);
            return;
        }
    }

    play_current_note();
}

void MySONG_play(const MySONG_chunk_t *song_start, uint32_t song_len, uint16_t bpm, bool loop) {
    if (song_start == NULL || song_len == 0) return;

    if (!initialized) {
        MySONG_init();
    }
	
	s_unit_ms = 30000U / bpm;
	if (s_unit_ms == 0) s_unit_ms = 1;

    // Evita race condition se si avvia un nuovo brano mentre uno � gi� in corso
    s_playing = false;

    if (s_timer == NULL) {
        s_timer = MyTIMER_get_handle(0);
        MyTIMER_init_timescale(s_timer, MILLISECONDS, FULL);
        MyTIMER_set_match_callback(s_timer, INTERRUPT_0, music_callback);
    }

    s_song = song_start;
    s_len = song_len;
    s_loop = loop;
    s_index = 0;
    s_playing = true;

    play_current_note();
	
}

