// пока понял , что у меня перемаркированный камень здесь "закончилися" шаблон(
#pragma once
#include "stm32f103xb.h" 
#include <FreeRTOS/Queue.hpp>

class CmsisUart1 {
private:
    CmsisUart1() = delete;
    CmsisUart1(const CmsisUart1&) = delete;
    CmsisUart1& operator=(const CmsisUart1&) = delete;

    inline static FreeRTOS::QueueBase<uint8_t>* m_rx_queue = nullptr;
    inline static FreeRTOS::QueueBase<uint8_t>* m_tx_queue = nullptr;

public:

    static void init(uint32_t baudrate, uint32_t pclk2Freq, FreeRTOS::QueueBase<uint8_t>& rxQueue, FreeRTOS::QueueBase<uint8_t>& txQueue) 
    {
        m_rx_queue = &rxQueue;
        m_tx_queue = &txQueue;

        RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
        GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
        GPIOA->CRH |= (GPIO_CRH_MODE9_1 | GPIO_CRH_CNF9_1);
        GPIOA->CRH &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
        GPIOA->CRH |= GPIO_CRH_CNF10_0;

        uint32_t usartdiv = (pclk2Freq + (baudrate / 2)) / baudrate;
        USART1->BRR = usartdiv;
        USART1->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE | USART_CR1_RXNEIE;
        NVIC_SetPriority(USART1_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY + 1);
        NVIC_EnableIRQ(USART1_IRQn);
    }

    static void sendString(const char* str) {
        if (!m_tx_queue) return;
        while (*str) {
            m_tx_queue->sendToBack(*str, portMAX_DELAY);
            str++;
        }
        
        FreeRTOS::Kernel::enterCritical();
        if (!(USART1->CR1 & USART_CR1_TXEIE)) {
            auto firstByte = m_tx_queue->receive(0);
            if (firstByte.has_value()) {
                USART1->DR = firstByte.value();
                USART1->CR1 |= USART_CR1_TXEIE;
            }
        }
        FreeRTOS::Kernel::exitCritical();
    }

    static void sendBuffer(const char* data, size_t size) {
        if (!m_tx_queue) return;
        for (size_t i = 0; i < size; ++i) {
            m_tx_queue->sendToBack(data[i], portMAX_DELAY);
        }
    
        // __disable_irq();
        FreeRTOS::Kernel::enterCritical();
        if (!(USART1->CR1 & USART_CR1_TXEIE)) {
            auto firstByte = m_tx_queue->receive(0);
            if (firstByte.has_value()) {
                USART1->DR = firstByte.value();
                USART1->CR1 |= USART_CR1_TXEIE;
            }
        }
        FreeRTOS::Kernel::exitCritical();
        // __enable_irq();
    }

    inline static void handleInterruptFromISR() {
        uint32_t sr = USART1->SR; 
        uint32_t cr1 = USART1->CR1; 

        if ((sr & USART_SR_RXNE) && (cr1 & USART_CR1_RXNEIE)) {
            uint8_t receivedByte = static_cast<uint8_t>(USART1->DR);
            bool higherPriorityTaskWoken = false;
            
            if (m_rx_queue) {
                m_rx_queue->sendToBackFromISR(higherPriorityTaskWoken, receivedByte);
            }
            
            if (higherPriorityTaskWoken) {
                portYIELD_FROM_ISR(pdTRUE);
            }
        }

        if ((sr & USART_SR_TXE) && (cr1 & USART_CR1_TXEIE)) {
            bool taskWoken = false;
            
            auto nextByte = m_tx_queue->receiveFromISR(taskWoken);

            if (nextByte.has_value()) {
                USART1->DR = nextByte.value();
            } else {
                USART1->CR1 &= ~USART_CR1_TXEIE;
            }

            if (taskWoken) {
                portYIELD_FROM_ISR(pdTRUE);
            }
        }
    }

    // static CmsisUart1* instance;

};

// CmsisUart1* CmsisUart1::instance = nullptr;

extern "C" {
    void USART1_IRQHandler(void) {
        // if (CmsisUart1::instance != nullptr) {
            CmsisUart1::handleInterruptFromISR();
        // }
    }
}