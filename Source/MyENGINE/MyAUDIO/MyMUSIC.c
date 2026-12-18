#include "MyMUSIC.h"
#include "MyRIT.h"

#define RIT_TICKS_PER_S 25000000

// write in [15:6]
static inline void SEND_DAC_IMPULSE_10bit(uint16_t val) {
	LPC_DAC->DACR = ((uint32_t)(val) & 0x3FFu) << 6;
}

#define SIN_WAVE_SAMPLES_NUM 45

const uint16_t SinTable[SIN_WAVE_SAMPLES_NUM] = {
    410, 467, 523, 576, 627, 673, 714, 749, 778,
    799, 813, 819, 817, 807, 789, 764, 732, 694, 
    650, 602, 550, 495, 438, 381, 324, 270, 217,
    169, 125, 87 , 55 , 30 , 12 , 2  , 0  , 6  ,   
    20 , 41 , 70 , 105, 146, 193, 243, 297, 353
};

void forge_sin_wave(void) {
	static int ticks=0;
	SEND_DAC_IMPULSE_10bit(SinTable[ticks]);
	ticks++;
	if(ticks==45) 
		ticks=0;
}

void MyMUSIC_init(void) {
	MyRIT_init();
	MyRIT_enable();
}

void MyMUSIC_play_note(MyMUSIC_notes_t freq, uint32_t time_ms) {
	MyRIT_bind(forge_sin_wave, freq ? RIT_TICKS_PER_S/(freq*SIN_WAVE_SAMPLES_NUM) : 0, 0);
}
