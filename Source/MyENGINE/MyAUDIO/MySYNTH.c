#include "MySYNTH.h"
#include "MyRIT.h"
#include "MyDAC.h"

// NOTE SYNTHESIS

#define RIT_TICKS_PER_S 100000000 // 1s
#define SIN_WAVE_SAMPLES_NUM 45
#define PRECOMP_TICKS (RIT_TICKS_PER_S / SIN_WAVE_SAMPLES_NUM) // 1s / 45


static const uint16_t SinTable[SIN_WAVE_SAMPLES_NUM] = {
    410, 467, 523, 576, 627, 673, 714, 749, 778,
    799, 813, 819, 817, 807, 789, 764, 732, 694, 
    650, 602, 550, 495, 438, 381, 324, 270, 217,
    169, 125, 87 , 55 , 30 , 12 , 2  , 0  , 6  ,   
    20 , 41 , 70 , 105, 146, 193, 243, 297, 353
};


static bool initialized = false;
void MySYNTH_init(void) {
	if (initialized) return;
	MyDAC_init();
	MyRIT_init(MYRIT_CLK_DIV1);
	initialized = true;
}

static volatile uint32_t cycles = 0;
static volatile uint32_t ticks = 0;
static volatile uint32_t target_cycles = UINT32_MAX;
static void forge_sin_wave(void) {
	MyDAC_set_value(SinTable[ticks]);
	ticks++;
	if(ticks==SIN_WAVE_SAMPLES_NUM) {
		ticks=0;
		cycles++;
	}
	if (cycles >= target_cycles) {
		MyRIT_stop();
		ticks=0;
		cycles=0;
		target_cycles = UINT32_MAX;
	}
}

void MySYNTH_play_note(uint16_t freq, uint32_t time_ms) {
	MyRIT_stop();
	uint32_t step_period = freq ? PRECOMP_TICKS/freq : 0;
	if (step_period > 0) {
		MyRIT_set_match_safe(step_period, 0);
		MyRIT_set_callback(forge_sin_wave);
		ticks=0;
		cycles=0;
		target_cycles = time_ms > 0 ? freq * time_ms / 1000 : UINT32_MAX;
		MyRIT_reset();
		MyRIT_start();
	}
}
