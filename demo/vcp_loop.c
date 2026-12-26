#include "stm32_compat.h"
#include "cdc_if.h"
#include "vcp_if.h"

static void soft_disconnect()
{
#if defined(STM32F103x6) || defined(STM32F103xB)

	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

	// Set low level on PA12 (D+)
	GPIOA->CRH &= ~(GPIO_CRH_CNF12_Msk | GPIO_CRH_MODE12_Msk);
	GPIOA->CRH |= (GPIO_CRH_MODE12_1);
	GPIOA->BRR |= GPIO_BRR_BR12;

	// Wait about 10 ms
	for (volatile uint32_t i = 0; i < 80000; i++)
	{
		__NOP();
	}

	// Release D+
	GPIOA->CRH &= ~(GPIO_CRH_MODE12_Msk);

#endif
}

int main(void)
{
	soft_disconnect();

	if(cdcif.init(&vcpif.usartif, 512, 512) == CDC_IF_STATUS_FAIL)
	{
		while(1);
	}

	while(1)
	{
		cdcif.process(&vcpif.usartif);

#if 0
		usart->loopback();
#else
		while(vcpif.available())
		{
			unsigned char byte;

			vcpif.read(&byte);
			vcpif.write(byte);
		}
#endif
	}
}
