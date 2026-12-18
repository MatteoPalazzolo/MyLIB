#pragma once
#include <stdint.h>
#include <stddef.h>
#include "LPC17xx.h"

typedef void (*void_callback_t)(void);

typedef enum {
    MYLIB_OK              =  0,
    MYLIB_ERR_NULL_PTR    = -1, // Puntatore NULL passato come argomento
    MYLIB_ERR_INVALID_ARG = -2, // Flag sconosciuto, period_ticks == 0, indice fuori range
    MYLIB_ERR_FULL        = -3, // Array di callback/task esaurito
    MYLIB_ERR_NOT_FOUND   = -4  // Elemento da rimuovere (es. in unbind) non trovato
} MyLIB_err_t;