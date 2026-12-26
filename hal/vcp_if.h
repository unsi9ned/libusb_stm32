#ifndef VCP_H
#define VCP_H

#include "usart_if.h"

#define VCP_STATUS_OK      (1)
#define VCP_STATUS_FAIL    (0)

typedef int            vcp_status_t;
typedef unsigned long  vcp_size_t;

typedef void          (*vcp_write_func)(unsigned char byte);
typedef vcp_status_t  (*vcp_read_func)(unsigned char *byte);
typedef vcp_size_t    (*vcp_bytes_available_func)(void);
typedef void          (*vcp_loopback_func)(void);

typedef struct
{
	usart_if_t               usartif;
	vcp_write_func           write;
	vcp_read_func            read;
	vcp_read_func            peak;
	vcp_bytes_available_func available;
	vcp_loopback_func        loopback;
}
vcp_if_t;

//------------------------------------------------------------------------------
// Virtual Com Port driver description
//------------------------------------------------------------------------------
extern vcp_if_t vcpif;

#endif // VCP_H
