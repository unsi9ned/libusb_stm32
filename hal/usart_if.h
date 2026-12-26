#ifndef USART_H
#define USART_H

#define USART_IF_STATUS_OK      (1)
#define USART_IF_STATUS_FAIL    (0)

typedef int                 usart_if_status_t;
typedef unsigned long       usart_if_size_t;

typedef enum
{
	USART_STOP_BITS_1 = 0,
	USART_STOP_BITS_0_5,
	USART_STOP_BITS_2,
	USART_STOP_BITS_1_5,
}
usart_if_stop_bits_t;

typedef enum
{
	USART_PARITY_NO = 0,
	USART_PARITY_EVEN,
	USART_PARITY_ODD
}
usart_if_parity_t;

typedef enum
{
	USART_DATA_BITS_8 = 0,
	USART_DATA_BITS_9
}
usart_if_data_bits_t;

typedef struct
{
	unsigned long         baud_rate;
	usart_if_stop_bits_t  stop_bits;
	usart_if_parity_t     parity;
	usart_if_data_bits_t  data_bits;
}
usart_config_t;

typedef usart_if_status_t (*usart_init_func)(usart_config_t cfg,
											 usart_if_size_t rx_fifo_size,
											 usart_if_size_t tx_fifo_size);
typedef usart_if_status_t (*usart_is_init_func)();
typedef void              (*usart_set_config_func)(usart_config_t cfg);
typedef void              (*usart_write_func)(unsigned char byte);
typedef usart_if_status_t (*usart_read_func)(unsigned char *byte);
typedef usart_if_size_t   (*usart_bytes_available_func)(void);

typedef struct
{
	usart_init_func             init;
	usart_is_init_func          is_init;
	usart_set_config_func       set_config;
	usart_write_func            write;
	usart_read_func             read;
	usart_bytes_available_func  available;
}
usart_if_t;

//------------------------------------------------------------------------------
// Драйвер
//------------------------------------------------------------------------------
extern const usart_if_t usart1Dev;

#endif //USART_H
