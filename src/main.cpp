/**
 * QUYAN OS - Main Entry Point
 * Hardware Test: ILI9341 + XPT2046 + FPS Counter
 * 
 * Features tested:
 * - ILI9341 initialization and landscape orientation
 * - Color tests (all palette colors)
 * - Geometric shapes (rect, circle, line)
 * - FPS counter and frame timing
 * - XPT2046 touch input with calibration
 * - Touch coordinate mapping
 * - Non-blocking loop architecture
 */

#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "touch.h"

// ============================================================================
// Performance Monitoring
// ============================================================================

struct PerformanceMetrics {
    uint32_t frame_time;
    uint32_t touch_poll_time;
    uint32_t draw_time;
    uint32_t last_update;
} perf = {0, 0, 0, 0};

// ============================================================================
// Test State
// ============================================================================

enum TestState {
    TEST_COLOR_PALETTE,
    TEST_SHAPES,
    TEST_TOUCH,
    TEST_ANIMATION
};

TestState current_test = TEST_COLOR_PALETTE;
uint32_t test_switch_timer = 0;
const uint32_t TEST_DURATION = 3000;  // 3 seconds per test

// ============================================================================
// Setup
// ============================================================================

void setup() {
    Serial.begin(115200);
    delay(500);
    
    DEBUG_PRINT("\n\n");
    DEBUG_PRINT("╔════════════════════════════════════════╗\n");
    DEBUG_PRINT("║     QUYAN OS - Hardware Test Suite    ║\n");
    DEBUG_PRINT("║  ILI9341 + XPT2046 on ESP32           ║\n");
    DEBUG_PRINT("╚════════════════════════════════════════╝\n\n");
    
    // Initialize display
    Display::init();
    DEBUG_PRINT("[SETUP] Display initialized\n");
    
    // Initialize touch
    Touch::init();
    DEBUG_PRINT("[SETUP] Touch initialized\n");
    
    // Clear screen
    Display::clear(COLOR_BLACK);
    DEBUG_PRINT("[SETUP] Setup complete!\n\n");
    
    test_switch_timer = millis();
}

// ============================================================================
// Drawing Test Functions
// ============================================================================

void test_color_palette() {
    static uint32_t color_index = 0;
    static uint32_t last_color_change = millis();
    
    if (millis() - last_color_change > 200) {
        Display::clear(COLOR_BLACK);
        
        // Draw color swatches
        uint16_t colors[] = {
            COLOR_BLACK,
            COLOR_DARK_BG,
            COLOR_DARK_PURPLE,
            COLOR_PURPLE,
            COLOR_ELECTRIC_PURPLE,
            COLOR_LIGHT_PURPLE,
            COLOR_WHITE,
            COLOR_GRAY,
            COLOR_DARK_GRAY,
            COLOR_ACCENT_CYAN,
            COLOR_ACCENT_RED,
            COLOR_BATTERY_FULL,
            COLOR_BATTERY_LOW,
            COLOR_WIFI_ON,
            COLOR_BT_ON
        };
        
        int num_colors = sizeof(colors) / sizeof(colors[0]);
        int colors_per_row = 5;
        int swatch_w = QUYAN_WIDTH / colors_per_row;
        int swatch_h = (QUYAN_HEIGHT - 40) / 3;
        
        for (int i = 0; i < num_colors; i++) {
            int row = i / colors_per_row;
            int col = i % colors_per_row;
            int x = col * swatch_w;
            int y = 30 + row * swatch_h;
            
            Display::fillRect(x, y, swatch_w - 1, swatch_h - 1, colors[i]);
            Display::drawRect(x, y, swatch_w - 1, swatch_h - 1, COLOR_WHITE);
        }
        
        // Title
        Display::drawString("COLOR PALETTE TEST", 10, 5, COLOR_WHITE, 2);
        
        last_color_change = millis();
        color_index++;
    }
}

void test_shapes() {
    Display::clear(COLOR_DARK_BG);
    
    // Title
    Display::drawString("GEOMETRIC SHAPES", 10, 5, COLOR_ELECTRIC_PURPLE, 2);
    
    // Draw various shapes
    int cx = QUYAN_WIDTH / 2;
    int cy = (QUYAN_HEIGHT / 2) + 20;
    
    // Rectangles
    Display::drawRect(20, 40, 60, 40, COLOR_ELECTRIC_PURPLE);
    Display::fillRect(100, 40, 60, 40, COLOR_LIGHT_PURPLE);
    
    // Circles
    Display::drawCircle(210, 60, 20, COLOR_ACCENT_CYAN);
    Display::fillCircle(260, 60, 15, COLOR_ACCENT_CYAN);
    
    // Lines (grid)
    for (int i = 0; i < 5; i++) {
        int x = 20 + i * 50;
        Display::drawLine(x, 130, x + 30, 180, COLOR_ELECTRIC_PURPLE);
    }
    
    // Text labels
    Display::drawString("Rect", 25, 190, COLOR_WHITE, 1);
    Display::drawString("Fill", 105, 190, COLOR_WHITE, 1);
    Display::drawString("Circle", 195, 190, COLOR_WHITE, 1);
}

void test_touch() {
    Display::clear(COLOR_DARK_BG);
    
    // Title
    Display::drawString("TOUCH CALIBRATION", 10, 5, COLOR_ELECTRIC_PURPLE, 2);
    Display::drawString("Tap to test", 10, 25, COLOR_LIGHT_PURPLE, 1);
    
    // Get touch point
    Touch::Point pt = Touch::getPoint();
    
    if (pt.pressed) {
        // Draw crosshair at touch position
        int size = 20;
        Display::drawLine(pt.x - size, pt.y, pt.x + size, pt.y, COLOR_ACCENT_CYAN);
        Display::drawLine(pt.x, pt.y - size, pt.x, pt.y + size, COLOR_ACCENT_CYAN);
        Display::fillCircle(pt.x, pt.y, 3, COLOR_ACCENT_RED);
        
        // Display coordinates
        char coord_text[40];
        snprintf(coord_text, sizeof(coord_text), "X:%d Y:%d", pt.x, pt.y);
        Display::drawString(coord_text, 10, 50, COLOR_WHITE, 2);
    } else {
        // Draw touch area hint
        Display::drawRect(40, 80, 240, 140, COLOR_DARK_PURPLE);
        Display::drawString("Touch screen", 80, 150, COLOR_GRAY, 2);
    }
    
    // Show touch status
    char status[30];
    snprintf(status, sizeof(status), "Status: %s", pt.pressed ? "TOUCHING" : "IDLE");
    Display::drawString(status, 10, 220, 
                       pt.pressed ? COLOR_ACCENT_GREEN : COLOR_GRAY, 1);
}

void test_animation() {
    static uint32_t anim_start = millis();
    uint32_t anim_time = (millis() - anim_start) % 2000;  // 2 second loop
    float progress = anim_time / 2000.0f;
    
    Display::clear(COLOR_DARK_BG);
    
    // Title
    Display::drawString("ANIMATION TEST", 10, 5, COLOR_ELECTRIC_PURPLE, 2);
    
    // Animated circle moving across screen
    int x = 40 + (int)(progress * (QUYAN_WIDTH - 80));
    int y = 80;
    int size = 10 + (int)(sin(progress * 3.14159 * 2) * 5);
    
    Display::fillCircle(x, y, size, COLOR_ELECTRIC_PURPLE);
    Display::drawCircle(x, y, size + 3, COLOR_LIGHT_PURPLE);
    
    // Progress bar
    int bar_w = (int)(progress * 200);
    Display::fillRect(20, 140, bar_w, 10, COLOR_ACCENT_CYAN);
    Display::drawRect(20, 140, 200, 10, COLOR_LIGHT_PURPLE);
    
    // FPS display
    char fps_text[20];
    snprintf(fps_text, sizeof(fps_text), "FPS: %d", Display::getFPS());
    Display::drawString(fps_text, 10, 210, COLOR_WHITE, 2);
}

// ============================================================================
// Debug Overlay
// ============================================================================

void draw_debug_overlay() {
    static uint32_t last_update = millis();
    
    if (millis() - last_update > 500) {  // Update every 500ms
        // Get metrics
        char debug_line[50];
        
        // FPS
        snprintf(debug_line, sizeof(debug_line), "FPS:%d", Display::getFPS());
        Display::drawString(debug_line, QUYAN_WIDTH - 80, QUYAN_HEIGHT - 30, 
                           COLOR_ELECTRIC_PURPLE, 1);
        
        // Free heap
        snprintf(debug_line, sizeof(debug_line), "Heap:%dKB", 
                ESP.getFreeHeap() / 1024);
        Display::drawString(debug_line, QUYAN_WIDTH - 80, QUYAN_HEIGHT - 15, 
                           COLOR_ELECTRIC_PURPLE, 1);
        
        last_update = millis();
    }
}

// ============================================================================
// Main Loop
// ============================================================================

void loop() {
    // Non-blocking loop - no delay()
    
    uint32_t frame_start = millis();
    
    // Check if we should switch tests
    if (millis() - test_switch_timer > TEST_DURATION) {
        current_test = (TestState)((current_test + 1) % 4);
        test_switch_timer = millis();
        DEBUG_PRINT("[TEST] Switching to test %d\n", current_test);
    }
    
    // Run current test
    Display::beginFrame();
    
    switch (current_test) {
        case TEST_COLOR_PALETTE:
            test_color_palette();
            break;
        case TEST_SHAPES:
            test_shapes();
            break;
        case TEST_TOUCH:
            test_touch();
            break;
        case TEST_ANIMATION:
            test_animation();
            break;
    }
    
    // Debug overlay
    draw_debug_overlay();
    
    Display::endFrame();
    
    // Performance timing
    perf.frame_time = millis() - frame_start;
    
    // Non-blocking frame limiting (~40 FPS)
    uint32_t frame_duration = millis() - frame_start;
    if (frame_duration < FRAME_TIME_MS) {
        delayMicroseconds((FRAME_TIME_MS - frame_duration) * 1000);
    }
}
