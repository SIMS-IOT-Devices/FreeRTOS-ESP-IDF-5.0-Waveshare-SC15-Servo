// Move Waveshare SC15 Servo by ESP32 using ESP IDF 5.3 to 0, 90 and 180 degrees via UART

#include <stdio.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"

// SC15 UART Details
#define SERVO_UART_PORT UART_NUM_1
#define SERVO_TX_PIN 18
#define SERVO_RX_PIN UART_PIN_NO_CHANGE // Only transmitting for position writes
#define SERVO_BAUD_RATE 1000000

// SC15 Protocol Definitions
#define SC15_BROADCAST_ID 0xFE
#define SC15_INST_WRITE   0x03
#define SC15_ADDR_POS     0x2A

// Initialize UART for SC15 communication
static void servo_uart_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = SERVO_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    // Configure UART parameters
    ESP_ERROR_CHECK(uart_param_config(SERVO_UART_PORT, &uart_config));
    
    // Set UART pins (TX active, RX not changed/disabled)
    ESP_ERROR_CHECK(uart_set_pin(SERVO_UART_PORT, SERVO_TX_PIN, SERVO_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    // Install UART driver
    ESP_ERROR_CHECK(uart_driver_install(SERVO_UART_PORT, 256, 0, 0, NULL, 0));
}

// Write target position to SC15 servo
// Position range: 0-1000 (corresponds to 0 to ~210 degrees)
static void sc15_set_position(uint8_t id, uint16_t position)
{
    if (position > 1000) {
        position = 1000;
    }

    uint8_t pos_l = position & 0xFF;
    uint8_t pos_h = (position >> 8) & 0xFF;
    
    // Packet definition for Write Data to Position Address (0x2A)
    // Formula for length: Parameter Length + 2
    // Parameters: Address, Pos_L, Pos_H (3 bytes)
    uint8_t length = 5; 
    uint8_t instruction = SC15_INST_WRITE;
    uint8_t address = SC15_ADDR_POS;

    int sum = id + length + instruction + address + pos_l + pos_h;
    uint8_t checksum = ~(sum & 0xFF);

    uint8_t packet[9] = {
        0xFF, 0xFF,
        id,
        length,
        instruction,
        address,
        pos_l,
        pos_h,
        checksum
    };

    uart_write_bytes(SERVO_UART_PORT, (const char*)packet, sizeof(packet));
}

// Convert angle (0-210) to position value (0-1000)
static uint16_t angle_to_pos(int angle)
{
    // Waveshare SC15 maps 0-1000 to roughly 0-210 degrees.
    // 0 deg -> 0
    // 90 deg -> 428
    // 180 deg -> 857
    if (angle < 0) angle = 0;
    if (angle > 210) angle = 210;
    return (uint16_t)((angle * 1000) / 210);
}

void app_main(void)
{
    // Initialize UART
    servo_uart_init();
    vTaskDelay(pdMS_TO_TICKS(200)); // Short delay after init

    while (1) {
        // Move to 0°
        printf("Moving to 0 degrees\n");
        sc15_set_position(SC15_BROADCAST_ID, angle_to_pos(0));
        vTaskDelay(pdMS_TO_TICKS(2000));

        // Move to 90°
        printf("Moving to 90 degrees\n");
        sc15_set_position(SC15_BROADCAST_ID, angle_to_pos(90));
        vTaskDelay(pdMS_TO_TICKS(2000));

        // Move to 180°
        printf("Moving to 180 degrees\n");
        sc15_set_position(SC15_BROADCAST_ID, angle_to_pos(180));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
