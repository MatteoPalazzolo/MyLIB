#include "LPC17xx.h"
#include "MyLED.h"

void MyLED_init(void) {
    LPC_PINCON->PINSEL4 &= 0xFFFF0000UL; // P2.0..P2.7 in modalità GPIO (00)
    LPC_GPIO2->FIODIR   |= 0x000000FFUL; // P2.0..P2.7 come Output
    LPC_GPIO2->FIOCLR    = 0x000000FFUL; // Spegne tutti i LED
}

void MyLED_deinit(void) {
    LPC_GPIO2->FIOCLR    = 0x000000FFUL; // Spegne prima di rilasciare
    LPC_GPIO2->FIODIR   &= 0xFFFFFF00UL; // P2.0..P2.7 ripristinati come Input
}

void MyLED_on(uint8_t index) {
    if (index >= MyLED_NUM) return;
    LPC_GPIO2->FIOSET = (1UL << index);
}

void MyLED_off(uint8_t index) {
    if (index >= MyLED_NUM) return;
    LPC_GPIO2->FIOCLR = (1UL << index);
}

void MyLED_toggle(uint8_t index) {
    if (index >= MyLED_NUM) return;
    if (LPC_GPIO2->FIOPIN & (1UL << index)) {
        MyLED_off(index);
    } else {
        MyLED_on(index);
    }
}

void MyLED_out(uint8_t value) {
    LPC_GPIO2->FIOSET = (uint32_t)value;
    LPC_GPIO2->FIOCLR = (uint32_t)(~value) & 0xFFUL;
}