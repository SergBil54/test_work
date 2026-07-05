// пока понял , что у меня перемаркированный камень здесь "закончилися" шаблон(
#pragma once
#include "usbd_cdc_if.h"
#include <FreeRTOS/Queue.hpp>

class CdcDevice {
private:
    // Конструкторы и операторы присваивания удалены
    CdcDevice() = delete;
    CdcDevice(const CdcDevice&) = delete;
    CdcDevice& operator=(const CdcDevice&) = delete;

    // Статические указатели на очереди FreeRTOS
    inline static FreeRTOS::QueueBase<uint8_t>* m_rx_queue = nullptr;
    inline static FreeRTOS::QueueBase<uint8_t>* m_tx_queue = nullptr;

    // Внутренний буфер для отправки пакетов USB
    inline static uint8_t m_tx_buffer[CDC_DATA_FS_OUT_PACKET_SIZE];
    inline static volatile bool m_connected = false;

public:
    static void init(FreeRTOS::QueueBase<uint8_t>& rxQueue, FreeRTOS::QueueBase<uint8_t>& txQueue) {
        m_rx_queue = &rxQueue;
        m_tx_queue = &txQueue;
        m_connected = false;
    }

    static bool isConnected() { 
        return m_connected; 
    }

    static void setConnectionState(bool connected) {
        m_connected = connected;
    }

    static void sendString(const char* str) {
        if (!m_connected || !m_tx_queue) return;
        
        while (*str) {
            m_tx_queue->sendToBack(static_cast<uint8_t>(*str), portMAX_DELAY);
            str++;
        }
        processTx();
    }

    static void sendBuffer(const char* data, size_t size) {
        if (!m_connected || !m_tx_queue) return;
        
        for (size_t i = 0; i < size; ++i) {
            m_tx_queue->sendToBack(static_cast<uint8_t>(data[i]), portMAX_DELAY);
        }
        processTx();
    }

    // Обработчик входящих пакетов из USB-прерывания (Вызывается из CDC_Receive_FS)
    static void handleRxInternal(uint8_t* Buf, uint32_t Len) {
        if (!m_rx_queue) return;
        
        bool higherPriorityTaskWoken = false;
        for (uint32_t i = 0; i < Len; i++) {
            m_rx_queue->sendToBackFromISR(higherPriorityTaskWoken, Buf[i]);
        }
        if (higherPriorityTaskWoken) {
            portYIELD_FROM_ISR(pdTRUE);
        }
    }

    // Выталкивание данных из очереди FreeRTOS в USB эндпоинт
    static void processTx() {
        if (!m_connected || !m_tx_queue) return;

        uint32_t bytesToTransmit = 0;
        
        // Получаем чистый дескриптор очереди FreeRTOS для Си-функций
        QueueHandle_t rawTxHandle = *reinterpret_cast<QueueHandle_t*>(m_tx_queue);

        if (uxQueueMessagesWaiting(rawTxHandle) == 0) return;

        while (bytesToTransmit < CDC_DATA_FS_OUT_PACKET_SIZE) {
            uint8_t byte = 0;
            if (xQueueReceive(rawTxHandle, &byte, 0) == pdPASS) {
                m_tx_buffer[bytesToTransmit++] = byte;
            } else {
                break;
            }
        }

        if (bytesToTransmit > 0) {
            while (CDC_Transmit_FS(m_tx_buffer, bytesToTransmit) == USBD_BUSY && m_connected) {
                if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
                    vTaskDelay(1);
                }
            }
        }
    }
};

// Глобальные Си-функции обратного вызова от USB стека
extern "C" {
    void CdcDevice_OnRx(uint8_t* buf, uint32_t len) {
        CdcDevice::handleRxInternal(buf, len);
    }

    void CdcDevice_OnChangeState(uint8_t isConnected) {
        CdcDevice::setConnectionState(isConnected != 0);
    }
}
