#ifndef CDC_IF_H
#define CDC_IF_H

#include "usart_if.h"

#define CDC_IF_STATUS_OK      (1)
#define CDC_IF_STATUS_FAIL    (0)

typedef int                cdc_if_status_t;
typedef unsigned long      cdc_if_size_t;

typedef cdc_if_status_t  (*cdc_if_init_func)(usart_if_t *usart,
											 cdc_if_size_t rx_fifo_size,
											 cdc_if_size_t tx_fifo_size);
typedef void             (*cdc_if_process_func)(usart_if_t *usart);

typedef struct
{
	/* Инициализация драйвера CDC */
	cdc_if_init_func            init;

	/* Обработка событий ядра USB */
	cdc_if_process_func         process;
}
cdc_if_t;

//------------------------------------------------------------------------------
// Описание интерфейса CDC
//------------------------------------------------------------------------------
extern cdc_if_t cdcif;

#endif // CDC_IF_H
