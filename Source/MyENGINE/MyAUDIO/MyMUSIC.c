#include "MyMUSIC.h"
#include "MyRIT.h"
#include "MyDAC.h"

// NOTE SYNTHESIS

#define RIT_TICKS_PER_S 100000000
#define SIN_WAVE_SAMPLES_NUM 45
#define PRECOMP_TICKS (RIT_TICKS_PER_S / SIN_WAVE_SAMPLES_NUM)


const uint16_t SinTable[SIN_WAVE_SAMPLES_NUM] = {
    410, 467, 523, 576, 627, 673, 714, 749, 778,
    799, 813, 819, 817, 807, 789, 764, 732, 694, 
    650, 602, 550, 495, 438, 381, 324, 270, 217,
    169, 125, 87 , 55 , 30 , 12 , 2  , 0  , 6  ,   
    20 , 41 , 70 , 105, 146, 193, 243, 297, 353
};

void forge_sin_wave(void) {
	static int ticks=0;
	MyDAC_set_value(SinTable[ticks]);
	ticks++;
	if(ticks==SIN_WAVE_SAMPLES_NUM) 
		ticks=0;
}


static bool initialized = false;
void MyMUSIC_init(void) {
	if (initialized) return;
	MyDAC_init();
	MyRIT_init(MYRIT_CLK_DIV1);
	initialized = true;
}

void MyMUSIC_play_note(uint16_t freq, uint32_t time_ms) {
	MyRIT_stop();
	uint32_t comptime = freq ? PRECOMP_TICKS/freq : 0;
	if (comptime > 0) {
		MyRIT_set_match_safe(comptime, 0);
		MyRIT_set_callback(forge_sin_wave);
		MyRIT_reset();
		MyRIT_start();
	}
}
