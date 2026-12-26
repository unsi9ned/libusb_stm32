#include <stdint.h>
#include <stdlib.h>
#include "vcp_if.h"

static usart_if_status_t  is_init = USART_IF_STATUS_FAIL;

//------------------------------------------------------------------------------
// Ring Buffers
//------------------------------------------------------------------------------
typedef struct
{
	struct
	{
		uint8_t isInit   :1;
		uint8_t          :1;
		uint8_t          :6;
	}
	status;

	volatile uint8_t * buffer;
	volatile uint32_t  head;
	volatile uint32_t  tail;
	volatile uint32_t  size;
}
tRingBuffer;

static tRingBuffer rxBuf = {.status = {.isInit = 0}, .buffer = 0};
static tRingBuffer txBuf = {.status = {.isInit = 0}, .buffer = 0};

//------------------------------------------------------------------------------
// Запись байта данных в буфер отправки
//------------------------------------------------------------------------------
static void tx_fifo_write(uint8_t byte)
{
	uint32_t next = (txBuf.head + 1) % txBuf.size;

	if(next == txBuf.tail) return;

	txBuf.buffer[txBuf.head] = byte;
	txBuf.head = next;
}

//------------------------------------------------------------------------------
// Извлечение байта данных из буфера отправки
//------------------------------------------------------------------------------
static vcp_status_t tx_fifo_read(uint8_t *byte)
{
	if(txBuf.head == txBuf.tail || !byte) return VCP_STATUS_FAIL;

	*byte = txBuf.buffer[txBuf.tail];
	txBuf.tail = (txBuf.tail + 1) % txBuf.size;

	return VCP_STATUS_OK;
}

//------------------------------------------------------------------------------
// Извлечение байта данных из буфера приема
//------------------------------------------------------------------------------
static vcp_status_t rx_fifo_read(uint8_t *byte)
{
	if(rxBuf.head == rxBuf.tail || !byte) return VCP_STATUS_FAIL;

	*byte = rxBuf.buffer[rxBuf.tail];
	rxBuf.tail = (rxBuf.tail + 1) % rxBuf.size;

	return VCP_STATUS_OK;
}

//------------------------------------------------------------------------------
// Запись байта данных в буфер приема
//------------------------------------------------------------------------------
static void rx_fifo_write(uint8_t byte)
{
	uint32_t next = (rxBuf.head + 1) % rxBuf.size;

	if(next == rxBuf.tail) return;

	rxBuf.buffer[rxBuf.head] = byte;
	rxBuf.head = next;
}

//------------------------------------------------------------------------------
// Чтение байта данных без удаления из буфера
//------------------------------------------------------------------------------
static vcp_status_t rx_fifo_peak(uint8_t *byte)
{
	if(rxBuf.head == rxBuf.tail || !byte) return VCP_STATUS_FAIL;
	*byte = rxBuf.buffer[rxBuf.tail];
	return VCP_STATUS_OK;
}

//------------------------------------------------------------------------------
// Узнать количество байт в буфере
//------------------------------------------------------------------------------
static uint32_t fifo_available(tRingBuffer * buf)
{
	if(!buf)
		return 0;

	uint32_t head = buf->head;
	uint32_t tail = buf->tail;

	if(head >= tail)
		return head - tail;
	else
	{
		return buf->size - tail + head;
	}
}

//------------------------------------------------------------------------------
// Узнать количество принятых байт
//------------------------------------------------------------------------------
static uint32_t rx_fifo_available()
{
	return fifo_available(&rxBuf);
}

//------------------------------------------------------------------------------
// Узнать количество байт готовых к отправке
//------------------------------------------------------------------------------
static uint32_t tx_fifo_available()
{
	return fifo_available(&txBuf);
}

//------------------------------------------------------------------------------
// Initialization
//------------------------------------------------------------------------------
static usart_if_status_t vcp_init(usart_config_t cfg,
                                  usart_if_size_t rx_fifo_size,
                                  usart_if_size_t tx_fifo_size)
{
	if(!rx_fifo_size || !tx_fifo_size) return USART_IF_STATUS_FAIL;

	/* Выделение памяти под буферы */
	if(!rxBuf.status.isInit)
	{
		rxBuf.size = rx_fifo_size;
		rxBuf.head = 0;
		rxBuf.tail = 0;
		rxBuf.buffer = (uint8_t*)malloc(rx_fifo_size);
	}

	if(!txBuf.status.isInit)
	{
		txBuf.size = tx_fifo_size;
		txBuf.head = 0;
		txBuf.tail = 0;
		txBuf.buffer = (uint8_t*)malloc(tx_fifo_size);
	}

	if(!rxBuf.buffer || !txBuf.buffer)
	{
		free((void*)rxBuf.buffer);
		free((void*)txBuf.buffer);
		rxBuf.buffer = NULL;
		txBuf.buffer = NULL;
		rxBuf.status.isInit = 0;
		txBuf.status.isInit = 0;

		return USART_IF_STATUS_FAIL;
	}

	is_init = USART_IF_STATUS_OK;
	return USART_IF_STATUS_OK;
}

//------------------------------------------------------------------------------
// Проверка состояние инициализации
//------------------------------------------------------------------------------
static usart_if_status_t vcp_is_init()
{
	return is_init;
}

//------------------------------------------------------------------------------
// Установка конфигурации UART. Пользователь переопределяет эту функцию
// при необходимости в структуре vcp_driver_t
//------------------------------------------------------------------------------
static void vcp_set_config(usart_config_t cfg)
{

}

//------------------------------------------------------------------------------
// Функция закольцовывает данные: отправляет обратно то, что принято
//------------------------------------------------------------------------------
void vcp_loopback(void)
{
	if(rx_fifo_available())
	{
		uint8_t byte;
		if(rx_fifo_read(&byte)) tx_fifo_write(byte);
	}
}


//------------------------------------------------------------------------------
// Virtual Com Port driver description
//------------------------------------------------------------------------------
vcp_if_t vcpif =
{
	.usartif =
	{
		.init = vcp_init,
		.is_init = vcp_is_init,
		.set_config = vcp_set_config,
		.write = rx_fifo_write,
		.read = tx_fifo_read,
		.available = tx_fifo_available,
	},

	.write = tx_fifo_write,
	.read = rx_fifo_read,
	.peak = rx_fifo_peak,
	.available = rx_fifo_available,
	.loopback = vcp_loopback,
};
