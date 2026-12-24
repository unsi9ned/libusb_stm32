#ifndef VCP_H
#define VCP_H

#define VCP_STATUS_OK      (0)
#define VCP_STATUS_FAIL    (1)

typedef int            vcp_status_t;
typedef unsigned long  vcp_size_t;

typedef enum
{
	VCP_STOP_BITS_1 = 0,
	VCP_STOP_BITS_0_5,
	VCP_STOP_BITS_2,
	VCP_STOP_BITS_1_5,
}
vcp_stop_bits_t;

typedef enum
{
	VCP_PARITY_NO = 0,
	VCP_PARITY_EVEN,
	VCP_PARITY_ODD
}
vcp_parity_t;

typedef enum
{
	VCP_DATA_BITS_8 = 0,
	VCP_DATA_BITS_9
}
vcp_data_bits_t;

typedef struct
{
	unsigned long      baud_rate;
	vcp_stop_bits_t    stop_bits;
	vcp_parity_t       parity;
	vcp_data_bits_t    data_bits;
}
vcp_config_t;

typedef void          (*vcp_preinit_func)(void);
typedef vcp_status_t  (*vcp_init_func)(vcp_size_t rx_fifo_size,
									   vcp_size_t tx_fifo_size,
									   vcp_preinit_func periph_init);
typedef void          (*vcp_set_config_func)(vcp_config_t cfg);
typedef void          (*vcp_write_func)(unsigned char byte);
typedef vcp_status_t  (*vcp_read_func)(unsigned char *byte);
typedef vcp_size_t    (*vcp_bytes_available_func)(void);
typedef void          (*vcp_loopback_func)(void);
typedef void          (*vcp_process_func)(void);

typedef struct
{
	vcp_init_func            init;
	vcp_set_config_func      set_config;
	vcp_write_func           write;
	vcp_read_func            read;
	vcp_read_func            peak;
	vcp_bytes_available_func available;
	vcp_loopback_func        loopback;
	vcp_process_func         process;
}
vcp_driver_t;

//------------------------------------------------------------------------------
// Virtual Com Port driver description
//------------------------------------------------------------------------------
extern vcp_driver_t VcpDev;

#endif // VCP_H
