#include "MyADC.h"
#include <stddef.h>

#define MYADC_PCOMP_POWER_BIT 12

#define MYADC_PCLK_ADC_BIT 24

#define MYADC_ADCR_DIVIDER_BIT 8
#define MYADC_ADCR_BURST_BIT 16
#define MYADC_ADCR_PDN_BIT 21
#define MYADC_ADCR_START_BIT 24

#define MYADC_ADINTEN_INTERRUPT_MODE_BIT 8

#define MYADC_TARGET_CLOCK 13000000
#define MYADC_CPU_CLOCK 100000000

#define MYADC_PINMODE_PULLUP  0UL // 0b00: LPC17xx reset default (pull-up enabled)
#define MYADC_PINMODE_NEITHER 2UL // 0b10: neither pull-up nor pull-down

static bool initialized = false;

struct adc_channel_ctx {
	MyADC_channel_id_t id;
	const volatile uint32_t *data_register;
	volatile uint32_t *pinsel_register;
	volatile uint32_t *pinmode_register;
	uint8_t pin_shift;
	uint32_t pin_func;
	bool enabled;
	bool generates_interrupt;

	MyADC_callback_t callback;
};

static struct adc_channel_ctx channels[MYADC_CHANNEL_COUNT] = {
	{
		.id = MYADC_CHANNEL_0,
		.data_register = &(LPC_ADC->ADDR0),
		.pinsel_register = &(LPC_PINCON->PINSEL1),
		.pinmode_register = &(LPC_PINCON->PINMODE1),
		.pin_shift = 14U,
		.pin_func = 1UL, // P0.23 -> AD0.0
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_1,
		.data_register = &(LPC_ADC->ADDR1),
		.pinsel_register = &(LPC_PINCON->PINSEL1),
		.pinmode_register = &(LPC_PINCON->PINMODE1),
		.pin_shift = 16U,
		.pin_func = 1UL, // P0.24 -> AD0.1
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_2,
		.data_register = &(LPC_ADC->ADDR2),
		.pinsel_register = &(LPC_PINCON->PINSEL1),
		.pinmode_register = &(LPC_PINCON->PINMODE1),
		.pin_shift = 18U,
		.pin_func = 1UL, // P0.25 -> AD0.2
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_3,
		.data_register = &(LPC_ADC->ADDR3),
		.pinsel_register = &(LPC_PINCON->PINSEL1),
		.pinmode_register = &(LPC_PINCON->PINMODE1),
		.pin_shift = 20U,
		.pin_func = 1UL, // P0.26 -> AD0.3
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_4,
		.data_register = &(LPC_ADC->ADDR4),
		.pinsel_register = &(LPC_PINCON->PINSEL3),
		.pinmode_register = &(LPC_PINCON->PINMODE3),
		.pin_shift = 28U,
		.pin_func = 3UL, // P1.30 -> AD0.4
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_5,
		.data_register = &(LPC_ADC->ADDR5),
		.pinsel_register = &(LPC_PINCON->PINSEL3),
		.pinmode_register = &(LPC_PINCON->PINMODE3),
		.pin_shift = 30U,
		.pin_func = 3UL, // P1.31 -> AD0.5 (LandTiger Potentiometer)
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_6,
		.data_register = &(LPC_ADC->ADDR6),
		.pinsel_register = &(LPC_PINCON->PINSEL0),
		.pinmode_register = &(LPC_PINCON->PINMODE0),
		.pin_shift = 6U,
		.pin_func = 2UL, // P0.3 -> AD0.6
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	},
	{
		.id = MYADC_CHANNEL_7,
		.data_register = &(LPC_ADC->ADDR7),
		.pinsel_register = &(LPC_PINCON->PINSEL0),
		.pinmode_register = &(LPC_PINCON->PINMODE0),
		.pin_shift = 4U,
		.pin_func = 2UL, // P0.2 -> AD0.7
		.enabled = false,
		.generates_interrupt = false,
		.callback = NULL
	}
};

static void adc_enable_pin(MyADC_channel_handle_t *handle) {
	// Set pin to ADC alternate function
	uint32_t sel = *(handle->pinsel_register);
	sel &= ~(3UL << handle->pin_shift);
	sel |=  (handle->pin_func << handle->pin_shift);
	*(handle->pinsel_register) = sel;

	// Disable pull-up/pull-down resistors for analog input
	uint32_t mode = *(handle->pinmode_register);
	mode &= ~(3UL << handle->pin_shift);
	mode |=  (MYADC_PINMODE_NEITHER << handle->pin_shift);
	*(handle->pinmode_register) = mode;
}

static void adc_disable_pin(MyADC_channel_handle_t *handle) {
	// Reset pin back to default GPIO function (0b00)
	*(handle->pinsel_register) &= ~(3UL << handle->pin_shift);

	// Restore default pin mode (pull-up enabled, 0b00)
	uint32_t mode = *(handle->pinmode_register);
	mode &= ~(3UL << handle->pin_shift);
	mode |=  (MYADC_PINMODE_PULLUP << handle->pin_shift);
	*(handle->pinmode_register) = mode;
}

static void adc_enable_channel(MyADC_channel_handle_t *handle) {
	LPC_ADC->ADCR |= (1UL << handle->id);
}
static void adc_disable_channel(MyADC_channel_handle_t *handle) {
	LPC_ADC->ADCR &= ~(1UL << handle->id);
}

static void adc_enable_interrupt(MyADC_channel_handle_t *handle) {
	LPC_ADC->ADINTEN |= (1UL << handle->id);
}
static void adc_disable_interrupt(MyADC_channel_handle_t *handle) {
	LPC_ADC->ADINTEN &= ~(1UL << handle->id);
}

MyLIB_err_t MyADC_init(MyADC_divider_t divider, MyADC_interrupt_mode_t interrupt_mode) {
	uint32_t clk_div;
    switch (divider) {
        case MYADC_DIVIDER_FULL:   clk_div = 1U; break;
        case MYADC_DIVIDER_HALF:   clk_div = 2U; break;
        case MYADC_DIVIDER_FOURTH:  clk_div = 4U; break;
        case MYADC_DIVIDER_EIGHTH: clk_div = 8U; break;
        default:     return MYLIB_ERR_INVALID_ARG;
    }
	
	// Power up
	LPC_SC->PCONP |= (1 << MYADC_PCOMP_POWER_BIT);
	
	// Divider
    uint32_t reg = LPC_SC->PCLKSEL0;
    reg &= ~(3UL << MYADC_PCLK_ADC_BIT);
    reg |=  ((uint32_t)divider << MYADC_PCLK_ADC_BIT);
    LPC_SC->PCLKSEL0 = reg;
	
	// Imposta il divider per ottenere una frequenza di 13MHz
	uint32_t pclk_hz = MYADC_CPU_CLOCK / clk_div;
	uint32_t target_div = (pclk_hz + MYADC_TARGET_CLOCK - 1UL) / MYADC_TARGET_CLOCK;
	uint8_t clk_divider = (target_div > 1U) ? (uint8_t)(target_div - 1U) : 0U;
	
	uint32_t adcr = LPC_ADC->ADCR;
	
	adcr &= ~(1UL << MYADC_ADCR_PDN_BIT); // Disattiva l'ADC
	adcr &= ~(0xFFUL); // Disabilita la lettura sui canali
	adcr &= ~(0xFFUL << 8);              // Clear CLKDIV (bits 15:8)
	adcr |= ((uint32_t)clk_divider << MYADC_ADCR_DIVIDER_BIT); // Set del divider
	adcr |= (1UL << MYADC_ADCR_BURST_BIT); // Imposta il burst bit a 1 (bit 16)
	adcr &= ~(0x7UL << MYADC_ADCR_START_BIT); // Disattiva la conversione
	LPC_ADC->ADCR = adcr;
	
	uint32_t adinten = LPC_ADC->ADINTEN;
	adinten &= ~(0xFF); // Disabilita tutti gli interrupt sui canali
	
	switch (interrupt_mode) {
		case MYADC_INTERRUPT_MODE_GLOBAL:
			adinten |= (1UL << MYADC_ADINTEN_INTERRUPT_MODE_BIT);
			break;
		case MYADC_INTERRUPT_MODE_CHANNEL:
			adinten &= ~(1UL << MYADC_ADINTEN_INTERRUPT_MODE_BIT);
			break;
	}
	LPC_ADC->ADINTEN = adinten;
	
	NVIC_EnableIRQ(ADC_IRQn); // Abilita gli interrupt dell'ADC
	
	int i;
	for (i = 0; i < MYADC_CHANNEL_COUNT; i++) {
		channels[i].enabled = false;
		channels[i].generates_interrupt = false;
	}
	initialized = true;
	return MYLIB_OK;
}

MyLIB_err_t MyADC_start() {
	if (!initialized) return MYLIB_ERR_FULL;
	LPC_ADC->ADCR |= (1UL << MYADC_ADCR_PDN_BIT);
	return MYLIB_OK;
}
MyLIB_err_t MyADC_stop() {
	if (!initialized) return MYLIB_ERR_FULL;
	LPC_ADC->ADCR &= ~(1UL << MYADC_ADCR_PDN_BIT);
	return MYLIB_OK;
}

MyLIB_err_t MyADC_convert() {
	if (!initialized) return MYLIB_ERR_FULL;
	uint32_t adcr = LPC_ADC->ADCR;
	adcr &= ~(0x7UL << MYADC_ADCR_START_BIT);
	adcr |= (1UL << MYADC_ADCR_START_BIT);
	LPC_ADC->ADCR = adcr;
	return MYLIB_OK;
}

MyADC_channel_handle_t *MyADC_get_channel_handle(MyADC_channel_id_t id) {
	if (id < 0 || id >= MYADC_CHANNEL_COUNT) return NULL;
	return &(channels[id]);
}

MyADC_channel_status_t MyADC_get_channel_status(MyADC_channel_handle_t *handle) {
	return (MyADC_channel_status_t) {
		.enabled = handle->enabled,
		.generates_interrupt = handle->generates_interrupt
	};
}
MyADC_read_result_t MyADC_read_channel(MyADC_channel_handle_t *handle) {
	uint32_t data_reg = *(handle->data_register);
	return (MyADC_read_result_t){
		.value = (uint16_t)((data_reg >> 4) & 0xFFF),
		.is_overrun = (bool)((data_reg >> 30) & 1),
		.is_new = (bool)((data_reg >> 31) & 1)
	};
}

MyLIB_err_t MyADC_enable_channel(MyADC_channel_handle_t *handle) {
	if (!handle->enabled) {
		adc_enable_pin(handle);
		adc_enable_channel(handle);
		handle->enabled = true;
	}
	return MYLIB_OK;
}
MyLIB_err_t MyADC_disable_channel(MyADC_channel_handle_t *handle) {
	if (handle->enabled) {
		adc_disable_channel(handle);
		adc_disable_pin(handle);
		handle->enabled = false;
	}
	return MYLIB_OK;
}

MyLIB_err_t MyADC_enable_channel_interrupt(MyADC_channel_handle_t *handle) {
	if (!handle->generates_interrupt) {
		adc_enable_interrupt(handle);
		handle->generates_interrupt = true;
	}
	return MYLIB_OK;
}
MyLIB_err_t MyADC_disable_channel_interrupt(MyADC_channel_handle_t *handle) {
	if (handle->generates_interrupt) {
		adc_disable_interrupt(handle);
		handle->generates_interrupt = false;
	}
	return MYLIB_OK;
}

MyLIB_err_t MyADC_set_channel_callback(MyADC_channel_handle_t *handle, MyADC_callback_t callback) {
	handle->callback = callback;
	return MYLIB_OK;
}

void ADC_IRQHandler(void) {
	int i;
	for (i = 0; i < MYADC_CHANNEL_COUNT; i++) {
		MyADC_channel_handle_t *handle = &(channels[i]);
		bool done = (LPC_ADC->ADSTAT >> i) & 1;
		if (handle->generates_interrupt && done && handle->callback != NULL) {
			handle->callback();
		}
		
		if ((LPC_ADC->ADSTAT >> i) & 1UL) {
			(void)*(handle->data_register);
		}
	}
}