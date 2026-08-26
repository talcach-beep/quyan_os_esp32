/**
 * QUYAN OS - Display Driver Implementation
 * LovyanGFX + ILI9341 Configuration for ESP32
 */

#include "config.h"
#include "display.h"

#define LOVYAN_GFX_HPP_
#include <LovyanGFX.hpp>

// ============================================================================
// LovyanGFX Custom Configuration for QUYAN OS
// ============================================================================

class LGFX_QuyaN : public lgfx::LGFX_Device {
    lgfx::Bus_SPI _bus_instance;
    lgfx::Panel_ILI9341 _panel_instance;
    
public:
    LGFX_QuyaN(void) {
        {
            // SPI bus configuration
            auto cfg = _bus_instance.config();
            cfg.spi_host = SPI2_HOST;       // Use HSPI (SPI2)
            cfg.spi_mode = 0;               // Mode 0
            cfg.freq_write = TFT_SPI_SPEED; // 40 MHz write
            cfg.freq_read = TFT_SPI_SPEED;  // 40 MHz read
            cfg.pin_sclk = TFT_SCLK;        // GPIO14
            cfg.pin_mosi = TFT_MOSI;        // GPIO13
            cfg.pin_miso = TFT_MISO;        // GPIO12
            cfg.pin_dc = TFT_DC;            // GPIO2 (Data/Command)
            cfg.pin_cs = TFT_CS;            // GPIO15
            
            // DMA configuration
            cfg.dma_channel = 1;            // DMA channel 1
            cfg.use_lock = true;            // Thread-safe
            
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }
        
        {
            // Panel (TFT controller) configuration
            auto cfg = _panel_instance.config();
            
            cfg.pin_cs = TFT_CS;            // GPIO15
            cfg.pin_rst = TFT_RST;          // -1 (not connected)
            cfg.pin_busy = -1;              // Not used
            
            cfg.panel_width = 240;          // Physical width
            cfg.panel_height = 320;         // Physical height
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = false;
            cfg.rgb_inv = false;
            cfg.frmctr1 = 0x00;
            cfg.frmctr2 = 0x00;
            cfg.frmctr3 = 0x00;
            cfg.mad_ctl = 0x00;
            cfg.colmod = 0x55;              // 16-bit RGB565
            
            _panel_instance.config(cfg);
        }
        
        setPanel(&_panel_instance);
    }
};

// ============================================================================
// Global Display Instance
// ============================================================================

LGFX_QuyaN lgfx_instance;
LGFX_QuyaN* Display::gfx = &lgfx_instance;
uint32_t Display::last_frame_time = 0;
uint32_t Display::frame_count = 0;
uint32_t Display::fps = 0;

// ============================================================================
// Display Implementation
// ============================================================================

void Display::init() {
    DEBUG_PRINT("[DISPLAY] Initializing ILI9341...\n");
    
    // Initialize GPIO for backlight
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);  // Backlight ON
    
    // Initialize LovyanGFX
    gfx->init();
    
    // Set to landscape orientation (rotation 1 = 320x240)
    gfx->setRotation(1);
    
    // Clear screen to black
    gfx->fillScreen(COLOR_BLACK);
    
    // Initialize timing
    last_frame_time = millis();
    frame_count = 0;
    fps = 0;
    
    DEBUG_PRINT("[DISPLAY] ILI9341 initialized (320x240 landscape)\n");
    DEBUG_PRINT("[DISPLAY] Backlight: ON\n");
}

void Display::setRotation(uint8_t rotation) {
    gfx->setRotation(rotation);
    DEBUG_PRINT("[DISPLAY] Rotation set to %d\n", rotation);
}

void Display::setBacklight(uint8_t brightness) {
    // Simple on/off based on brightness threshold
    if (brightness > 128) {
        digitalWrite(TFT_BL, HIGH);
    } else {
        digitalWrite(TFT_BL, LOW);
    }
}

void Display::clear(uint16_t color) {
    gfx->fillScreen(color);
}

// Drawing primitives
void Display::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    gfx->fillRect(x, y, w, h, color);
}

void Display::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    gfx->drawRect(x, y, w, h, color);
}

void Display::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    gfx->drawLine(x0, y0, x1, y1, color);
}

void Display::drawCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    gfx->drawCircle(x, y, r, color);
}

void Display::fillCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    gfx->fillCircle(x, y, r, color);
}

void Display::drawString(const char* text, int16_t x, int16_t y, uint16_t color, uint8_t size) {
    gfx->setTextSize(size);
    gfx->setTextColor(color);
    gfx->setCursor(x, y);
    gfx->print(text);
}

void Display::beginFrame() {
    // Frame timing start (can be used for dirty region tracking)
}

void Display::endFrame() {
    // Update FPS counter
    uint32_t now = millis();
    uint32_t elapsed = now - last_frame_time;
    
    if (elapsed >= 1000) {
        fps = frame_count;
        frame_count = 0;
        last_frame_time = now;
    }
    frame_count++;
}

void Display::pushBuffer() {
    // LovyanGFX handles DMA push automatically
}

uint32_t Display::getFrameTime() {
    return millis() - last_frame_time;
}

uint8_t Display::getFPS() {
    return fps;
}

LGFX_QuyaN* Display::getInstance() {
    return gfx;
}
