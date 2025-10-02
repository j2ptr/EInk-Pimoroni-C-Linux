#ifndef INKY_AC073TC1A_H
#define INKY_AC073TC1A_H

#include <stdio.h>
#include <vector>
#include <string>
#include <tuple>
#include <array>
#include <cstdint> // For uint8_t

// Define color constants
#define BLACK 0
#define WHITE 1
#define GREEN 2
#define BLUE 3
#define RED 4
#define YELLOW 5
#define ORANGE 6
#define CLEAN 7 // This is often used for a "clear" state or white background

// Default Pin Definitions (refer to Raspberry Pi 5 pinout if different)
// These typically align with the BCM numbering.
#define RESET_PIN_DEFAULT 27  // PIN13 (BCM 27)
#define BUSY_PIN_DEFAULT 17   // PIN11 (BCM 17)
#define DC_PIN_DEFAULT 22     // PIN15 (BCM 22)
#define CS0_PIN_DEFAULT 8     // PIN24 (BCM 8 / SPI0 CS0)

// AC073TC1A Commands (from Python driver)
#define AC073TC1_PSR 0x00
#define AC073TC1_PWR 0x01
#define AC073TC1_POF 0x02
#define AC073TC1_POFS 0x03
#define AC073TC1_PON 0x04
#define AC073TC1_BTST1 0x05
#define AC073TC1_BTST2 0x06
#define AC073TC1_DSLP 0x07
#define AC073TC1_BTST3 0x08
#define AC073TC1_DTM 0x10
#define AC073TC1_DSP 0x11
#define AC073TC1_DRF 0x12
#define AC073TC1_IPC 0x13
#define AC073TC1_PLL 0x30
#define AC073TC1_TSC 0x40
#define AC073TC1_TSE 0x41
#define AC073TC1_TSW 0x42
#define AC073TC1_TSR 0x43
#define AC073TC1_CDI 0x50
#define AC073TC1_LPD 0x51
#define AC073TC1_TCON 0x60
#define AC073TC1_TRES 0x61
#define AC073TC1_DAM 0x65
#define AC073TC1_REV 0x70
#define AC073TC1_FLG 0x71
#define AC073TC1_AMV 0x80
#define AC073TC1_VV 0x81
#define AC073TC1_VDCS 0x82
#define AC073TC1_T_VDCS 0x84
#define AC073TC1_AGID 0x86
#define AC073TC1_CMDH 0xAA
#define AC073TC1_CCSET 0xE0
#define AC073TC1_PWS 0xE3
#define AC073TC1_TSSET 0xE6

// SPI modes
#define _SPI_COMMAND_MODE 0
#define _SPI_DATA_MODE 1

// Define the SPI chunk size (e.g., 4KB, common for spidev)
#define _SPI_CHUNK_SIZE 4096

// Forward declarations for GPIO, SPI, I2C classes from gpioinit.h
class GPIO;
class SPI;
class I2C;

class Inky {
public:
    // Display resolution
    // Note: The Python driver uses (800, 480) for AC073TC1A.
    // The tuple contains: width, height, rotation, offset_x, offset_y, resolution_setting
    const std::array<int, 2> _RESOLUTION_7_3_INCH = {800, 480};
    const std::tuple<int, int, int, int, int, int> _RESOLUTION =
        std::make_tuple(_RESOLUTION_7_3_INCH[0], _RESOLUTION_7_3_INCH[1], 0, 0, 0, 0b11);

    // Structure to hold RGB color values
    struct Color {
        std::array<int, 3> rgb;
    };

    // Palettes (from Python driver)
    const std::array<Color, 8> DESATURATED_PALETTE = {{
        {{0, 0, 0}},        // Black
        {{255, 255, 255}},  // White
        {{0, 255, 0}},      // Green
        {{0, 0, 255}},      // Blue
        {{255, 0, 0}},      // Red
        {{255, 255, 0}},    // Yellow
        {{255, 140, 0}},    // Orange
        {{255, 255, 255}}   // Clear (often maps to white for the display)
    }};

    const std::array<Color, 8> SATURATED_PALETTE = {{
        {{0, 0, 0}},        // Black
        {{217, 242, 255}},  // White
        {{3, 124, 76}},     // Green
        {{27, 46, 198}},    // Blue
        {{245, 80, 34}},    // Red
        {{255, 255, 68}},   // Yellow
        {{239, 121, 44}},   // Orange
        {{255, 255, 255}}   // Clear (often maps to white for the display)
    }};

    // Constructor with default pin values
    Inky(int cs_pin = CS0_PIN_DEFAULT, int dc_pin = DC_PIN_DEFAULT,
         int reset_pin = RESET_PIN_DEFAULT, int busy_pin = BUSY_PIN_DEFAULT);

    // Destructor
    ~Inky();

    // Public methods
    void setup();
    void set_pixel(int x, int y, uint8_t v);
    void show(bool busy_wait = true);
    void set_border(uint8_t colour);
    // For set_image, we'll need to define how image data is passed (e.g., raw pixel buffer)
    void set_image(const std::vector<uint8_t>& image_data, int image_width, int image_height, float saturation = 0.5);


private:
    // Pin numbers
    int cs_pin_;
    int dc_pin_;
    int reset_pin_;
    int busy_pin_;

    // Display dimensions
    int width_;
    int height_;
    int cols_;
    int rows_;
    int rotation_;
    int offset_x_;
    int offset_y_;
    int resolution_setting_;
    uint8_t border_colour_; // Border color, though AC073TC1A might not support it directly

    // Flip flags
    bool h_flip_;
    bool v_flip_;

    // GPIO, SPI, I2C objects (dynamically allocated)
    GPIO* gpio_cs_;
    GPIO* gpio_dc_;
    GPIO* gpio_reset_;
    GPIO* gpio_busy_;
    SPI* spi_bus_;
    // I2C* i2c_bus_; // For EEPROM, not implemented yet

    // Internal flag to track if setup has been run
    bool _gpio_setup;

    // Display buffer (rows x cols)
    std::array<std::array<uint8_t, 800>, 480> buf_; // [row][col] -> [height][width]


    // Private helper methods
    void _busy_wait(double timeout_seconds);
    void _spi_write(bool dc, const std::vector<uint8_t>& values);
    void _send_command(uint8_t command, const std::vector<uint8_t>& data = {});
    void _send_data(const std::vector<uint8_t>& data);
    void _update(const std::vector<uint8_t>& buf_to_send);
    std::vector<uint8_t> _palette_blend(float saturation);

    // EEPROM handling would go here, if implemented.
    // This currently relies on the Python eeprom.py for reading.
    // EPDType eeprom_data_; // If you port the EEPROM reading

};

#endif // INKY_AC073TC1A_H

