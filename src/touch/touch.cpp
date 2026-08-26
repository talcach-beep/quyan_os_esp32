/**
 * QUYAN OS - Touch Input Implementation
 * XPT2046 on SPI1 (VSPI)
 */

#include "config.h"
#include "touch.h"
#include <XPT2046_Touchscreen.h>
#include <SPI.h>

// ============================================================================
// XPT2046 Configuration
// ============================================================================

// Custom SPI for touch (VSPI / SPI1)
SPIClass vspi_touch(VSPI);

// XPT2046 instance (CS pin, IRQ pin)
XPT2046_Touchscreen ts_instance(TOUCH_CS, TOUCH_IRQ);

// ============================================================================
// Touch Class Static Members
// ============================================================================

int16_t Touch::calibrated_min_x = TOUCH_MIN_X;
int16_t Touch::calibrated_max_x = TOUCH_MAX_X;
int16_t Touch::calibrated_min_y = TOUCH_MIN_Y;
int16_t Touch::calibrated_max_y = TOUCH_MAX_Y;

Touch::Point Touch::last_point = {0, 0, false};
uint32_t Touch::last_poll_time = 0;

// ============================================================================
// Touch Implementation
// ============================================================================

void Touch::init() {
    DEBUG_PRINT("[TOUCH] Initializing XPT2046...\n");
    
    // Initialize VSPI for touch controller
    vspi_touch.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
    
    // Initialize touchscreen with custom SPI
    ts_instance.begin(vspi_touch);
    ts_instance.setRotation(TOUCH_ROTATION);
    
    // Set calibration
    calibrate(TOUCH_MIN_X, TOUCH_MAX_X, TOUCH_MIN_Y, TOUCH_MAX_Y);
    
    DEBUG_PRINT("[TOUCH] XPT2046 initialized\n");
    DEBUG_PRINT("[TOUCH] Calibration: X[%d,%d] Y[%d,%d]\n", 
                calibrated_min_x, calibrated_max_x, 
                calibrated_min_y, calibrated_max_y);
}

Touch::Point Touch::getPoint() {
    last_poll_time = micros();
    
    if (ts_instance.touched()) {
        TS_Point raw = ts_instance.getPoint();
        
        // Convert raw ADC values to screen coordinates
        // Map X: calibrated_min_x -> 0, calibrated_max_x -> QUYAN_WIDTH
        int16_t screen_x = map(raw.x, calibrated_min_x, calibrated_max_x, 0, QUYAN_WIDTH);
        int16_t screen_y = map(raw.y, calibrated_min_y, calibrated_max_y, 0, QUYAN_HEIGHT);
        
        // Clamp to valid range
        screen_x = constrain(screen_x, 0, QUYAN_WIDTH - 1);
        screen_y = constrain(screen_y, 0, QUYAN_HEIGHT - 1);
        
        last_point.x = screen_x;
        last_point.y = screen_y;
        last_point.pressed = true;
        
        #if TOUCH_DEBUG_ENABLED
        DEBUG_PRINT("[TOUCH] Raw: (%d, %d) -> Screen: (%d, %d)\n", 
                    raw.x, raw.y, screen_x, screen_y);
        #endif
    } else {
        last_point.pressed = false;
    }
    
    return last_point;
}

bool Touch::isTouched() {
    return ts_instance.touched();
}

void Touch::calibrate(int16_t min_x, int16_t max_x, int16_t min_y, int16_t max_y) {
    calibrated_min_x = min_x;
    calibrated_max_x = max_x;
    calibrated_min_y = min_y;
    calibrated_max_y = max_y;
    
    DEBUG_PRINT("[TOUCH] Calibration updated\n");
}

void Touch::getRawPoint(int16_t& raw_x, int16_t& raw_y) {
    if (ts_instance.touched()) {
        TS_Point raw = ts_instance.getPoint();
        raw_x = raw.x;
        raw_y = raw.y;
    }
}

uint32_t Touch::getTouchPollTime() {
    return micros() - last_poll_time;
}
