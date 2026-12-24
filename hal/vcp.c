#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "stm32_compat.h"
#include "usb.h"
#include "usb_cdc.h"
#include "vcp.h"

#define CDC_EP0_SIZE    0x08
#define CDC_RXD_EP      0x01
#define CDC_TXD_EP      0x81
#define CDC_DATA_SZ     0x40
#define CDC_NTF_EP      0x82
#define CDC_NTF_SZ      0x08

#define CDC_PROTOCOL    USB_PROTO_NONE

/* Declaration of the report descriptor */
struct cdc_config {
    struct usb_config_descriptor        config;
    struct usb_iad_descriptor           comm_iad;
    struct usb_interface_descriptor     comm;
    struct usb_cdc_header_desc          cdc_hdr;
    struct usb_cdc_call_mgmt_desc       cdc_mgmt;
    struct usb_cdc_acm_desc             cdc_acm;
    struct usb_cdc_union_desc           cdc_union;
    struct usb_endpoint_descriptor      comm_ep;
    struct usb_interface_descriptor     data;
    struct usb_endpoint_descriptor      data_eprx;
    struct usb_endpoint_descriptor      data_eptx;
} __attribute__((packed));

/* Device descriptor */
static const struct usb_device_descriptor device_desc = {
    .bLength            = sizeof(struct usb_device_descriptor),
    .bDescriptorType    = USB_DTYPE_DEVICE,
    .bcdUSB             = VERSION_BCD(2,0,0),
    .bDeviceClass       = USB_CLASS_IAD,
    .bDeviceSubClass    = USB_SUBCLASS_IAD,
    .bDeviceProtocol    = USB_PROTO_IAD,
    .bMaxPacketSize0    = CDC_EP0_SIZE,
    .idVendor           = 0x0483,
    .idProduct          = 0x5740,
    .bcdDevice          = VERSION_BCD(1,0,0),
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = INTSERIALNO_DESCRIPTOR,
    .bNumConfigurations = 1,
};

/* Device configuration descriptor */
static const struct cdc_config config_desc = {
    .config = {
        .bLength                = sizeof(struct usb_config_descriptor),
        .bDescriptorType        = USB_DTYPE_CONFIGURATION,
        .wTotalLength           = sizeof(struct cdc_config),
        .bNumInterfaces         = 2,
        .bConfigurationValue    = 1,
        .iConfiguration         = NO_DESCRIPTOR,
        .bmAttributes           = USB_CFG_ATTR_RESERVED | USB_CFG_ATTR_SELFPOWERED,
        .bMaxPower              = USB_CFG_POWER_MA(100),
    },
    .comm_iad = {
        .bLength = sizeof(struct usb_iad_descriptor),
        .bDescriptorType        = USB_DTYPE_INTERFASEASSOC,
        .bFirstInterface        = 0,
        .bInterfaceCount        = 2,
        .bFunctionClass         = USB_CLASS_CDC,
        .bFunctionSubClass      = USB_CDC_SUBCLASS_ACM,
        .bFunctionProtocol      = CDC_PROTOCOL,
        .iFunction              = NO_DESCRIPTOR,
    },
    .comm = {
        .bLength                = sizeof(struct usb_interface_descriptor),
        .bDescriptorType        = USB_DTYPE_INTERFACE,
        .bInterfaceNumber       = 0,
        .bAlternateSetting      = 0,
        .bNumEndpoints          = 1,
        .bInterfaceClass        = USB_CLASS_CDC,
        .bInterfaceSubClass     = USB_CDC_SUBCLASS_ACM,
        .bInterfaceProtocol     = CDC_PROTOCOL,
        .iInterface             = NO_DESCRIPTOR,
    },
    .cdc_hdr = {
        .bFunctionLength        = sizeof(struct usb_cdc_header_desc),
        .bDescriptorType        = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType     = USB_DTYPE_CDC_HEADER,
        .bcdCDC                 = VERSION_BCD(1,1,0),
    },
    .cdc_mgmt = {
        .bFunctionLength        = sizeof(struct usb_cdc_call_mgmt_desc),
        .bDescriptorType        = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType     = USB_DTYPE_CDC_CALL_MANAGEMENT,
        .bmCapabilities         = 0,
        .bDataInterface         = 1,

    },
    .cdc_acm = {
        .bFunctionLength        = sizeof(struct usb_cdc_acm_desc),
        .bDescriptorType        = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType     = USB_DTYPE_CDC_ACM,
        .bmCapabilities         = 0,
    },
    .cdc_union = {
        .bFunctionLength        = sizeof(struct usb_cdc_union_desc),
        .bDescriptorType        = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType     = USB_DTYPE_CDC_UNION,
        .bMasterInterface0      = 0,
        .bSlaveInterface0       = 1,
    },
    .comm_ep = {
        .bLength                = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType        = USB_DTYPE_ENDPOINT,
        .bEndpointAddress       = CDC_NTF_EP,
        .bmAttributes           = USB_EPTYPE_INTERRUPT,
        .wMaxPacketSize         = CDC_NTF_SZ,
        .bInterval              = 0xFF,
    },
    .data = {
        .bLength                = sizeof(struct usb_interface_descriptor),
        .bDescriptorType        = USB_DTYPE_INTERFACE,
        .bInterfaceNumber       = 1,
        .bAlternateSetting      = 0,
        .bNumEndpoints          = 2,
        .bInterfaceClass        = USB_CLASS_CDC_DATA,
        .bInterfaceSubClass     = USB_SUBCLASS_NONE,
        .bInterfaceProtocol     = USB_PROTO_NONE,
        .iInterface             = NO_DESCRIPTOR,
    },
    .data_eprx = {
        .bLength                = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType        = USB_DTYPE_ENDPOINT,
        .bEndpointAddress       = CDC_RXD_EP,
        .bmAttributes           = USB_EPTYPE_BULK,
        .wMaxPacketSize         = CDC_DATA_SZ,
        .bInterval              = 0x01,
    },
    .data_eptx = {
        .bLength                = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType        = USB_DTYPE_ENDPOINT,
        .bEndpointAddress       = CDC_TXD_EP,
        .bmAttributes           = USB_EPTYPE_BULK,
        .wMaxPacketSize         = CDC_DATA_SZ,
        .bInterval              = 0x01,
    },
};

static const struct usb_string_descriptor lang_desc     = USB_ARRAY_DESC(USB_LANGID_ENG_US);
static const struct usb_string_descriptor manuf_desc_en = USB_STRING_DESC("Open source USB stack for STM32");
static const struct usb_string_descriptor prod_desc_en  = USB_STRING_DESC("CDC Loopback demo");
static const struct usb_string_descriptor *const dtable[] = {
    &lang_desc,
    &manuf_desc_en,
    &prod_desc_en,
};

static vcp_status_t  udev_is_init = VCP_STATUS_FAIL;
static usbd_device   udev;
static uint32_t	     ubuf[0x20];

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
// COM Port Configuration
//------------------------------------------------------------------------------
static struct usb_cdc_line_coding cdc_line = {
    .dwDTERate          = 115200,
    .bCharFormat        = USB_CDC_1_STOP_BITS,
    .bParityType        = USB_CDC_NO_PARITY,
    .bDataBits          = 8,
};

static usbd_respond cdc_getdesc (usbd_ctlreq *req, void **address, uint16_t *length) {
    const uint8_t dtype = req->wValue >> 8;
    const uint8_t dnumber = req->wValue & 0xFF;
    const void* desc;
    uint16_t len = 0;
    switch (dtype) {
    case USB_DTYPE_DEVICE:
        desc = &device_desc;
        break;
    case USB_DTYPE_CONFIGURATION:
        desc = &config_desc;
        len = sizeof(config_desc);
        break;
    case USB_DTYPE_STRING:
        if (dnumber < 3) {
            desc = dtable[dnumber];
        } else {
            return usbd_fail;
        }
        break;
    default:
        return usbd_fail;
    }
    if (len == 0) {
        len = ((struct usb_header_descriptor*)desc)->bLength;
    }
    *address = (void*)desc;
    *length = len;
    return usbd_ack;
}


static usbd_respond cdc_control(usbd_device *dev, usbd_ctlreq *req, usbd_rqc_callback *callback) {
    if (((USB_REQ_RECIPIENT | USB_REQ_TYPE) & req->bmRequestType) == (USB_REQ_INTERFACE | USB_REQ_CLASS)
        && req->wIndex == 0 ) {
        switch (req->bRequest) {
        case USB_CDC_SET_CONTROL_LINE_STATE:
            return usbd_ack;
        case USB_CDC_SET_LINE_CODING:
            memcpy(&cdc_line, req->data, sizeof(cdc_line));

			vcp_config_t cfg;
			cfg.baud_rate = cdc_line.dwDTERate;

			switch(cdc_line.bCharFormat)
			{
				case USB_CDC_1_STOP_BITS: cfg.stop_bits = VCP_STOP_BITS_1;     break;
				case USB_CDC_1_5_STOP_BITS: cfg.stop_bits = VCP_STOP_BITS_1_5; break;
				case USB_CDC_2_STOP_BITS: cfg.stop_bits = VCP_STOP_BITS_2;     break;
				default: cfg.stop_bits = VCP_STOP_BITS_1;                      break;
			}

			if(cdc_line.bDataBits == 9) cfg.data_bits = VCP_DATA_BITS_9;
			else                        cfg.data_bits = VCP_DATA_BITS_8;

			switch(cdc_line.bParityType)
			{
				case USB_CDC_NO_PARITY: cfg.parity = VCP_PARITY_NO;     break;
				case USB_CDC_EVEN_PARITY: cfg.parity = VCP_PARITY_EVEN; break;
				case USB_CDC_ODD_PARITY: cfg.parity = VCP_PARITY_ODD;   break;
				default: cfg.parity = VCP_PARITY_NO;                    break;
			}

			VcpDev.set_config(cfg);

            return usbd_ack;
        case USB_CDC_GET_LINE_CODING:
            dev->status.data_ptr = &cdc_line;
            dev->status.data_count = sizeof(cdc_line);
            return usbd_ack;
        default:
            return usbd_fail;
        }
    }
    return usbd_fail;
}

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
// Колбэк по приему данных от хоста
//------------------------------------------------------------------------------
static void cdc_rxonly(usbd_device *dev, uint8_t event, uint8_t ep)
{
	static uint8_t fifo[CDC_DATA_SZ];
	int32_t sz = usbd_ep_read(dev, ep, fifo, CDC_DATA_SZ);

	for (int i = 0; i < sz; i++)
	{
		rx_fifo_write(fifo[i]);
	}
}

//------------------------------------------------------------------------------
// Колбэк по запросу данных от хоста
//------------------------------------------------------------------------------
static void cdc_txonly(usbd_device *dev, uint8_t event, uint8_t ep)
{
}

static void cdc_rxtx(usbd_device *dev, uint8_t event, uint8_t ep) {
    if (event == usbd_evt_eptx) {
        cdc_txonly(dev, event, ep);
    } else {
        cdc_rxonly(dev, event, ep);
    }
}

static usbd_respond cdc_setconf (usbd_device *dev, uint8_t cfg) {
    switch (cfg) {
    case 0:
        /* deconfiguring device */
        usbd_ep_deconfig(dev, CDC_NTF_EP);
        usbd_ep_deconfig(dev, CDC_TXD_EP);
        usbd_ep_deconfig(dev, CDC_RXD_EP);
        usbd_reg_endpoint(dev, CDC_RXD_EP, 0);
        usbd_reg_endpoint(dev, CDC_TXD_EP, 0);
        return usbd_ack;
    case 1:
        /* configuring device */
        usbd_ep_config(dev, CDC_RXD_EP, USB_EPTYPE_BULK /*| USB_EPTYPE_DBLBUF*/, CDC_DATA_SZ);
        usbd_ep_config(dev, CDC_TXD_EP, USB_EPTYPE_BULK /*| USB_EPTYPE_DBLBUF*/, CDC_DATA_SZ);
        usbd_ep_config(dev, CDC_NTF_EP, USB_EPTYPE_INTERRUPT, CDC_NTF_SZ);
        usbd_reg_endpoint(dev, CDC_RXD_EP, cdc_rxtx);
        usbd_reg_endpoint(dev, CDC_TXD_EP, cdc_rxtx);
        usbd_ep_write(dev, CDC_TXD_EP, 0, 0);
        return usbd_ack;
    default:
        return usbd_fail;
    }
}

#if defined(CDC_USE_IRQ)
	#if defined(STM32L052xx) || defined(STM32F070xB) || \
		defined(STM32F042x6)
		#define USB_HANDLER     USB_IRQHandler
		#define USB_NVIC_IRQ    USB_IRQn
	#elif defined(STM32L100xC) || defined(STM32G4)
		#define USB_HANDLER     USB_LP_IRQHandler
		#define USB_NVIC_IRQ    USB_LP_IRQn
	#elif defined(USBD_PRIMARY_OTGHS) && \
		(defined(STM32F446xx) || defined(STM32F429xx))
		#define USB_HANDLER     OTG_HS_IRQHandler
		#define USB_NVIC_IRQ    OTG_HS_IRQn
		/* WA. With __WFI/__WFE interrupt will not be fired
		 * faced with F4 series and OTGHS only
		 */
		#undef  __WFI
		#define __WFI __NOP
	#elif defined(STM32L476xx) || defined(STM32F429xx) || \
		  defined(STM32F105xC) || defined(STM32F107xC) || \
		  defined(STM32F446xx) || defined(STM32F411xE) || \
		  defined(STM32H743xx)
		#define USB_HANDLER     OTG_FS_IRQHandler
		#define USB_NVIC_IRQ    OTG_FS_IRQn
	#elif defined(STM32F103x6)
		#define USB_HANDLER     USB_LP_CAN1_RX0_IRQHandler
		#define USB_NVIC_IRQ    USB_LP_CAN1_RX0_IRQn
	#elif defined(STM32F103xE)
		#define USB_HANDLER     USB_LP_CAN1_RX0_IRQHandler
		#define USB_NVIC_IRQ    USB_LP_CAN1_RX0_IRQn
	#else
		#error Not supported
	#endif
#endif

void USB_HANDLER(void) {
    if(udev_is_init == VCP_STATUS_OK) usbd_poll(&udev);
}

//------------------------------------------------------------------------------
// Initialization
//------------------------------------------------------------------------------
static vcp_status_t vcp_init(vcp_size_t rx_fifo_size,
                             vcp_size_t tx_fifo_size,
                             vcp_preinit_func periph_init)
{
	if(!rx_fifo_size || !tx_fifo_size) return VCP_STATUS_FAIL;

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

		return VCP_STATUS_FAIL;
	}

	/* Предварительная инициализация периферии, если нужно */
	if(periph_init) periph_init();

	/* Инициализация ядра USB */
	usbd_init(&udev, &usbd_hw, CDC_EP0_SIZE, ubuf, sizeof(ubuf));
	usbd_reg_config(&udev, cdc_setconf);
	usbd_reg_control(&udev, cdc_control);
	usbd_reg_descr(&udev, cdc_getdesc);
	udev_is_init = VCP_STATUS_OK;
#if defined(CDC_USE_IRQ)
	NVIC_EnableIRQ(USB_NVIC_IRQ);
#endif
	usbd_enable(&udev, true);
	usbd_connect(&udev, true);

	return VCP_STATUS_OK;
}

//------------------------------------------------------------------------------
// Установка конфигурации UART. Пользователь переопределяет эту функцию
// при необходимости в структуре vcp_driver_t
//------------------------------------------------------------------------------
static void vcp_set_config(vcp_config_t cfg)
{

}

static void vcp_loopback()
{
	while(rx_fifo_available())
	{
		uint8_t byte = 0;
		rx_fifo_read(&byte);
		tx_fifo_write(byte);
	}
}

//------------------------------------------------------------------------------
// Обработка событий usb_core и отправка данных от устройсва к хосту
//------------------------------------------------------------------------------
static void vcp_process()
{
	static uint8_t fifo[CDC_DATA_SZ];
	static uint32_t fifo_pos = 0;
	static int32_t expected = 0;
	int32_t sent;
	uint16_t available = tx_fifo_available();

#if !defined(CDC_USE_IRQ)
	if(udev_is_init == VCP_STATUS_OK) usbd_poll(&udev);
#endif

	// Сначала досылаем старые данные
	if(expected > 0)
		goto send;
	else if(!available)
		return;

	// Подгружаем в фифо новые данные
	fifo_pos = 0;
	expected = (available > CDC_DATA_SZ) ? CDC_DATA_SZ : available;

	for (int i = 0; i < expected; i++)
	{
		tx_fifo_read(&fifo[i]);
	}

send:
	// Пробуем отправить все данные
	sent = usbd_ep_write(&udev, CDC_TXD_EP, &fifo[fifo_pos], expected);

	if(sent != -1)
	{
		expected -= sent;
		fifo_pos += sent;
	}

}

//------------------------------------------------------------------------------
// Virtual Com Port driver description
//------------------------------------------------------------------------------
vcp_driver_t VcpDev =
{
	.init = vcp_init,
	.set_config = vcp_set_config,
	.write = tx_fifo_write,
	.read = rx_fifo_read,
	.peak = rx_fifo_peak,
	.available = rx_fifo_available,
	.loopback = vcp_loopback,
	.process = vcp_process,
};
