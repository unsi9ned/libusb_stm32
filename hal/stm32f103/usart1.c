#include <stm32f1xx.h>
#include "usart_if.h"

//------------------------------------------------------------------------------
// Приемный буфер
//------------------------------------------------------------------------------
#define BUF_SIZE          (256)
volatile static uint8_t   rx_buffer[BUF_SIZE];
volatile static uint32_t  tail = 0;

// Счетчик прерываний по заполнению буффера
volatile static uint32_t  rx_buf_TCI_count = 0;

//------------------------------------------------------------------------------
// Состояние инициализации
//------------------------------------------------------------------------------
static usart_if_status_t init_status = USART_IF_STATUS_FAIL;

//------------------------------------------------------------------------------
// Настройка канала DMA
//------------------------------------------------------------------------------
static void USART1_DMA_Init(){

	DMA_Channel_TypeDef * dma = (DMA_Channel_TypeDef *)DMA1_Channel5;

	//Включаем тактирование DMA
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;

	//Запретить канал и сбросить настройки
	dma->CCR = 0;
	//Адрес буффера приема
	dma->CMAR = (uint32_t)((uint32_t*)rx_buffer);
	//Адрес регистра UART, откуда берутся данные
	dma->CPAR = (uint32_t)((uint32_t*)(&USART1->DR));

	//Режим память-память отключен
	//Уровень приоритета 0
	//Единица данных байт
	//Инкремент указателя памяти
	//Инкремент указателя периферии отключен
	//Режим цикличности включен
	//Чтение из периферии
	dma->CCR = DMA_CCR_MINC | DMA_CCR_CIRC;

	//Настройка прерываний
	//Прерывания по ошибке обмена
	//Прерывания по завершению обмена
	dma->CCR |= DMA_CCR_TEIE | DMA_CCR_TCIE;

	//Включить прерывания
	NVIC_EnableIRQ(DMA1_Channel5_IRQn);
}

//------------------------------------------------------------------------------
// Запустить работу DMA по приему данных в USART
//------------------------------------------------------------------------------
static void USART1_DMA_Start()
{
	//Выключаем DMA
	DMA1_Channel5->CCR &= ~DMA_CCR_EN;
	//Количество данных для обмена
	DMA1_Channel5->CNDTR = BUF_SIZE;
	//Сброс всех прерываний по DMA
	DMA1->IFCR |= DMA_IFCR_CTCIF5;
	//Включаем DMA
	DMA1_Channel5->CCR |= DMA_CCR_EN;
}

//------------------------------------------------------------------------------
// Инициализация USART1
//------------------------------------------------------------------------------
static void USART1_Init(void)
{
	// Включение тактирования GPIO, USART и альтернативных функций GPIO
	RCC->APB2ENR |=   RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;

	// Настройка PORTA.9 для TX; PORTA.10 для RX
	GPIOA->CRH   &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
	GPIOA->CRH   |=   GPIO_CRH_MODE9 | GPIO_CRH_CNF9_1;
	GPIOA->CRH   &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
	GPIOA->CRH   |=   GPIO_CRH_CNF10_0;

	// Задание режима работы
	USART1->BRR   =   0x1D4C;                            //Скорость обмена 9600 бод
	USART1->CR1  &=  ~USART_CR1_M;                       //8 бит данных
	USART1->CR2  &=  ~USART_CR2_STOP;                    //Число стоп-битов = 1

	// Включение передатчика и приемника
	USART1->CR1  |=   USART_CR1_TE;
	USART1->CR1  |=   USART_CR1_RE;

	// Настройка прерываний
	USART1->SR &= ~USART_SR_RXNE;
	USART1->SR &= ~USART_SR_TC;
#if 1
	NVIC_DisableIRQ(USART1_IRQn);
#else
	NVIC_EnableIRQ (USART1_IRQn);
	USART1->CR1  |= USART_CR1_TCIE;
	USART1->CR1  |= USART_CR1_RXNEIE;
#endif

	//Включить DMA режим для приема
	USART1->CR3 |= USART_CR3_DMAR;

	//Включение модуля USART1
	USART1->CR1  |=   USART_CR1_UE;
}

//------------------------------------------------------------------------------
// Обработчик прерывания DMA5
//------------------------------------------------------------------------------
void DMA1_Channel5_IRQHandler(void)
{
	//Обмен завершен
	if(DMA1->ISR & DMA_ISR_TCIF5)
	{
		rx_buf_TCI_count++;
	}

	//Половина обмена завершена
	if(DMA1->ISR & DMA_ISR_HTIF5)
	{

	}

	//Ошибка обмена
	if(DMA1->ISR & DMA_ISR_TEIF5)
	{

	}

	//Очистка флагов GIF, TEIF, HTIF и TCIF
	DMA1->IFCR |= DMA_IFCR_CGIF5;
}

//------------------------------------------------------------------------------
// Изменить конфигурацию USART
//------------------------------------------------------------------------------
void usart_set_config(usart_config_t cfg)
{
	if(cfg.data_bits == USART_DATA_BITS_8)
	{
		USART1->CR1 &= ~USART_CR1_M;
	}
	else
	{
		USART1->CR1 |= USART_CR1_M;
	}

	switch(cfg.parity)
	{
		case USART_PARITY_NO:
			USART1->CR1 &= ~USART_CR1_PCE;
		break;

		case USART_PARITY_EVEN:
			USART1->CR1 &= ~USART_CR1_PS;
			USART1->CR1 |= USART_CR1_PCE;
		break;

		case USART_PARITY_ODD:
			USART1->CR1 |= USART_CR1_PS;
			USART1->CR1 |= USART_CR1_PCE;
		break;
	}

	switch(cfg.stop_bits)
	{
		case USART_STOP_BITS_1:
			USART1->CR2 &= ~USART_CR2_STOP;
		break;

		case USART_STOP_BITS_0_5:
			USART1->CR2 &= ~USART_CR2_STOP;
			USART1->CR2 |= USART_CR2_STOP_0;
		break;

		case USART_STOP_BITS_2:
			USART1->CR2 &= ~USART_CR2_STOP;
			USART1->CR2 |= USART_CR2_STOP_1;
		break;

		case USART_STOP_BITS_1_5:
			USART1->CR2 |= USART_CR2_STOP;
		break;
	}

	USART1->BRR = (72000000UL / cfg.baud_rate) & 0xFFFFUL;
}

//------------------------------------------------------------------------------
// Инициализация UART и DMA
//------------------------------------------------------------------------------
usart_if_status_t usart_init(usart_config_t cfg,
							 usart_if_size_t rx_fifo_size,
							 usart_if_size_t tx_fifo_size)
{
	/* В драйвере не используются */
	(void*)rx_fifo_size;
	(void*)tx_fifo_size;

	if(init_status == USART_IF_STATUS_FAIL)
	{
		USART1_Init();
		usart_set_config(cfg);
		USART1_DMA_Init();
		USART1_DMA_Start();
		init_status = USART_IF_STATUS_OK;
	}

	return USART_IF_STATUS_OK;
}

//------------------------------------------------------------------------------
// Проверка состояния инициализации
//------------------------------------------------------------------------------
usart_if_status_t usart_is_init()
{
	return init_status;
}

//------------------------------------------------------------------------------
// Отправка одного байта
//------------------------------------------------------------------------------
void usart_write(uint8_t byte)
{
	while(!(USART1->SR & USART_SR_TXE));
	USART1->DR = byte;
}

//------------------------------------------------------------------------------
// Индекс головы
//------------------------------------------------------------------------------
static uint32_t head_index()
{
	// Сколько осталось принять байт до заполнения буффера
	uint32_t bytes_num_left = DMA1_Channel5->CNDTR;

	// Голова буфера (последний индекс, по которому производилась запись)
	uint32_t tail = (BUF_SIZE - bytes_num_left) % BUF_SIZE;

	return tail;
}

//------------------------------------------------------------------------------
// Чтение одного байта
//------------------------------------------------------------------------------
usart_if_status_t usart_read(uint8_t *byte)
{
	usart_if_status_t status = USART_IF_STATUS_FAIL;

	if(!byte) return USART_IF_STATUS_FAIL;

	// Переполнение буфера
	if (rx_buf_TCI_count > 1)
	{
		tail = head_index();
		rx_buf_TCI_count = 0;
		*byte = 0;
	}
	else if (rx_buf_TCI_count == 1)
	{
		// Переполнение буфера
		if(head_index() >= tail)
		{
			tail = head_index();
			rx_buf_TCI_count = 0;
			*byte = 0;
		}
		// Есть n принятых байт, где n <= размер буфера
		else
		{
			// Берем первый символ в очереди
			*byte = rx_buffer[tail];

			// Обнуляем данный байт в буфере
			rx_buffer[tail] = 0;

			// Сдвигаем хвост очереди
			tail++;

			if (tail == BUF_SIZE)
			{
				tail = 0;
				rx_buf_TCI_count--;
			}

			status = USART_IF_STATUS_OK;
		}
	}
	else if (rx_buf_TCI_count == 0)
	{
		//Новых данных нет
		if (tail == head_index())
		{
			*byte = 0;
		}
		else if (tail < head_index())
		{
			// Берем первый символ в очереди
			*byte = rx_buffer[tail];

			// Обнуляем данный байт в буфере
			rx_buffer[tail] = 0;

			// Сдвигаем хвост очереди
			tail++;

			if (tail == BUF_SIZE)
			{
				tail = 0;
			}

			status = USART_IF_STATUS_OK;
		}
	}

	return status;
}

//------------------------------------------------------------------------------
// Узнать сколько принято данных
//------------------------------------------------------------------------------
usart_if_size_t usart_bytes_available()
{
	uint32_t bytesNum = 0;
	uint32_t head = head_index();

	if(head >= tail)
	{
		bytesNum = head - tail;
	}
	else
	{
		bytesNum = BUF_SIZE - tail + head;
	}

	return bytesNum;
}

//------------------------------------------------------------------------------
// Описание драйвера
//------------------------------------------------------------------------------
const usart_if_t usart1Dev =
{
	.init = usart_init,
	.is_init = usart_is_init,
	.set_config = usart_set_config,
	.write = usart_write,
	.read = usart_read,
	.available = usart_bytes_available,
};

