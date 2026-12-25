#pragma once
#include "esp_lcd_panel_io.h"
inline esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t, int, int, int, int, const void *) { return 0; }
// Pilote d'écran et bus SPI : sans effet sur PC (seule l'image en mémoire compte)
struct spi_bus_config_t {};
struct esp_lcd_panel_io_spi_config_t {};
struct esp_lcd_panel_dev_config_t { int reset_gpio_num, rgb_ele_order, bits_per_pixel; };
#define ST7735_PANEL_BUS_SPI_CONFIG(...) spi_bus_config_t{}
#define ST7735_PANEL_IO_SPI_CONFIG(...) esp_lcd_panel_io_spi_config_t{}
#define SPI2_HOST 0
#define SPI_DMA_CH_AUTO 0
#define LCD_RGB_ELEMENT_ORDER_BGR 0
#define MALLOC_CAP_DMA 0
inline int spi_bus_initialize(int, spi_bus_config_t *, int) { return 0; }
inline int esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t, esp_lcd_panel_io_spi_config_t *, esp_lcd_panel_io_handle_t *) { return 0; }
inline int esp_lcd_new_panel_st7735(esp_lcd_panel_io_handle_t, esp_lcd_panel_dev_config_t *, esp_lcd_panel_handle_t *) { return 0; }
inline int esp_lcd_panel_reset(esp_lcd_panel_handle_t) { return 0; }
inline int esp_lcd_panel_init(esp_lcd_panel_handle_t) { return 0; }
inline int esp_lcd_panel_invert_color(esp_lcd_panel_handle_t, bool) { return 0; }
inline int esp_lcd_panel_set_gap(esp_lcd_panel_handle_t, int, int) { return 0; }
inline int esp_lcd_panel_swap_xy(esp_lcd_panel_handle_t, bool) { return 0; }
inline int esp_lcd_panel_mirror(esp_lcd_panel_handle_t, bool, bool) { return 0; }
inline int esp_lcd_panel_disp_on_off(esp_lcd_panel_handle_t, bool) { return 0; }
inline void *heap_caps_malloc(size_t n, int) { return malloc(n); }
