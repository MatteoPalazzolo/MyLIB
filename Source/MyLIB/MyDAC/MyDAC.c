#include "LPC17xx.h"
#include "MyDAC.h"

void MyDAC_init(void) {
	LPC_PINCON->PINSEL1 |= (1 << 21);
    LPC_PINCON->PINSEL1 &= ~(1 << 20);
	LPC_GPIO0->FIODIR |= (1<<26);   // P0.26 (AOUT) come uscita
}

// write in [15:6]
void MyDAC_set_value(uint16_t val_10bit) {
	LPC_DAC->DACR = ((uint32_t)(val_10bit) & 0x3FFu) << 6;
}
