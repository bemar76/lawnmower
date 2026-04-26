#include "lcd.h"
#include "config.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static const char *TAG = "lcd";

/* PCF8574 bit assignments (standard I2C LCD backpack wiring) */
#define PCF_BL  0x08  /* backlight */
#define PCF_EN  0x04  /* HD44780 Enable strobe */
#define PCF_RW  0x02  /* R/W — always 0 (write) */
#define PCF_RS  0x01  /* Register Select: 0=cmd, 1=data */

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;

/* ── Low-level PCF8574 helpers ─────────────────────────────────────────── */

static void pcf_write(uint8_t data)
{
    i2c_master_transmit(s_dev, &data, 1, 50);
}

static void pulse_en(uint8_t data)
{
    pcf_write(data & ~PCF_EN);    /* 1. data stable, EN low  (setup time) */
    esp_rom_delay_us(1);
    pcf_write(data | PCF_EN);     /* 2. EN high              (strobe)     */
    esp_rom_delay_us(1);
    pcf_write(data & ~PCF_EN);    /* 3. EN low — HD44780 latches data here */
    esp_rom_delay_us(50);         /*    most commands settle in < 37 µs   */
}

/* Send one nibble (must be pre-shifted to bits 7:4) with flags */
static void write_nibble(uint8_t nibble, uint8_t flags)
{
    pulse_en((nibble & 0xF0) | PCF_BL | flags);
}

/* Send a full byte as two nibbles */
static void send_byte(uint8_t byte, uint8_t flags)
{
    write_nibble(byte & 0xF0, flags);          /* upper nibble first */
    write_nibble((byte << 4) & 0xF0, flags);   /* then lower nibble  */
}

static void lcd_cmd(uint8_t cmd)
{
    send_byte(cmd, 0);
    esp_rom_delay_us(100);   /* most commands finish in < 37 µs */
}

static void lcd_char(uint8_t ch)
{
    send_byte(ch, PCF_RS);
}

/* ── Public API ─────────────────────────────────────────────────────────── */

esp_err_t lcd_init(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port                    = I2C_NUM_0,
        .sda_io_num                  = CFG_LCD_SDA_GPIO,
        .scl_io_num                  = CFG_LCD_SCL_GPIO,
        .clk_source                  = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt           = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &s_bus));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = CFG_LCD_I2C_ADDR,
        .scl_speed_hz    = 100000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev));

    /* HD44780 init sequence in 4-bit mode */
    vTaskDelay(pdMS_TO_TICKS(50));     /* ≥ 40 ms after power-on */

    pcf_write(PCF_BL);                 /* backlight on, no strobe */
    vTaskDelay(pdMS_TO_TICKS(1));

    /* Three 0x30 nibbles to ensure 8-bit state before switching */
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(5));
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(1));
    write_nibble(0x30, 0); vTaskDelay(pdMS_TO_TICKS(1));

    write_nibble(0x20, 0); vTaskDelay(pdMS_TO_TICKS(1)); /* switch to 4-bit */

    lcd_cmd(0x28);  /* 4-bit, 2 lines, 5×8 font */
    lcd_cmd(0x08);  /* display off */
    lcd_cmd(0x01);  /* clear */
    vTaskDelay(pdMS_TO_TICKS(3));
    lcd_cmd(0x06);  /* entry mode: increment cursor, no shift */
    lcd_cmd(0x0C);  /* display on, cursor off, blink off */

    ESP_LOGI(TAG, "LCD ready (SDA=%d SCL=%d addr=0x%02X)",
             CFG_LCD_SDA_GPIO, CFG_LCD_SCL_GPIO, CFG_LCD_I2C_ADDR);
    return ESP_OK;
}

void lcd_clear(void)
{
    lcd_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(3));   /* clear needs 1.52 ms */
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    /* HD44780 DDRAM offsets: row 0=0x00, row 1=0x40 */
    static const uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};
    lcd_cmd(0x80 | (row_offsets[row & 0x03] + col));
}

void lcd_print(const char *str)
{
    while (*str) {
        lcd_char((uint8_t)*str++);
    }
}

void lcd_printf(uint8_t row, uint8_t col, const char *fmt, ...)
{
    char buf[17];  /* 16 visible chars + NUL */
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    /* Pad with spaces to overwrite any leftover characters on the row */
    int len = (int)strlen(buf);
    while (len < 16) { buf[len++] = ' '; }
    buf[16] = '\0';

    lcd_set_cursor(row, col);
    lcd_print(buf);
}
