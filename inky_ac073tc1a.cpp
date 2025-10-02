#include <stdio.h>
#include "inky_ac073tc1a.h"
#include "gpioinit.h" // Include gpioinit.h for GPIO, SPI, I2C classes
#include <array>
#include <unistd.h>   // For usleep
#include <stdexcept>  // For std::runtime_error
#include <iostream>   // For std::cerr
#include <time.h>     // For time(NULL) in _busy_wait
#include <string.h>   // For strerror
#include <errno.h>    // For errno
#include <algorithm>  // For std::min

// Constructor for the Inky class
Inky::Inky(int cs_pin, int dc_pin, int reset_pin, int busy_pin) :
    // Initialize member variables with provided pin numbers
    // cs_pin_ is still stored for reference but not managed as a GPIO object
    cs_pin_(cs_pin),
    dc_pin_(dc_pin),
    reset_pin_(reset_pin),
    busy_pin_(busy_pin),
    h_flip_(false), // Default horizontal flip to false
    v_flip_(false), // Default vertical flip to false
    _gpio_setup(false) // Set setup flag to false initially
{
    // Initialize resolution members
    width_ = _RESOLUTION_7_3_INCH[0];
    height_ = _RESOLUTION_7_3_INCH[1];
    cols_ = _RESOLUTION_7_3_INCH[0]; // For this display, cols = width
    rows_ = _RESOLUTION_7_3_INCH[1]; // For this display, rows = height
    rotation_ = std::get<2>(_RESOLUTION); // Get rotation from the tuple (should be 0)
    offset_x_ = std::get<3>(_RESOLUTION); // Get offset_x (should be 0)
    offset_y_ = std::get<4>(_RESOLUTION); // Get offset_y (should be 0)
    resolution_setting_ = std::get<5>(_RESOLUTION); // Get resolution_setting (should be 0b11)

    // Initialize the buffer with zeros (equivalent to numpy.zeros((rows, cols), dtype=numpy.uint8))
    for (auto& row : buf_) {
        row.fill(0);
    }

    // Initialize GPIO and SPI pointers to nullptr
    // gpio_cs_ is removed as a managed GPIO object
    gpio_dc_ = nullptr;
    gpio_reset_ = nullptr;
    gpio_busy_ = nullptr;
    spi_bus_ = nullptr;
    // i2c_bus_ = nullptr; // EEPROM reading not implemented yet
}

// Setup method to initialize GPIO and SPI
void Inky::setup() {
    if (!_gpio_setup) {
        try {
            // Initialize GPIO lines for DC, RESET, BUSY pins
            // "gpiochip0" is the common chipname for Raspberry Pi GPIO
            // CS pin is NOT managed here; it's handled by the spidev kernel module.
            gpio_dc_ = new GPIO("gpiochip0", dc_pin_, true);     // DC pin as output
            gpio_reset_ = new GPIO("gpiochip0", reset_pin_, true); // Reset pin as output
            gpio_busy_ = new GPIO("gpiochip0", busy_pin_, false); // Busy pin as input

            // Set initial values for output pins
            gpio_dc_->set_value(false);     // DC inactive low (command mode)
            gpio_reset_->set_value(true);   // Reset inactive high

            // Initialize SPI bus using /dev/spidev0.0
            // The spidev driver will manage CS0 (BCM 8) automatically.
            spi_bus_ = new SPI("/dev/spidev0.0", 5000000, SPI_MODE_0); // 5MHz speed, SPI_MODE_0

            _gpio_setup = true; // Mark setup as complete

            // Reset sequence
            gpio_reset_->set_value(false); // Pull reset low
            usleep(100000);                 // Wait 100ms
            gpio_reset_->set_value(true);  // Pull reset high
            usleep(100000);                 // Wait 100ms

            // Wait for busy signal to clear after initial reset
            _busy_wait(1.0); // Allow 1 second for initial busy signal to go low

            // Sending init commands to display (from inky_ac073tc1a.py)
            _send_command(AC073TC1_CMDH, {0x49, 0x55, 0x20, 0x08, 0x09, 0x18});
            _send_command(AC073TC1_PWR, {0x3F, 0x00, 0x32, 0x2A, 0x0E, 0x2A});
            _send_command(AC073TC1_PSR, {0x5F, 0x69});
            _send_command(AC073TC1_POFS, {0x00, 0x54, 0x00, 0x44});
            _send_command(AC073TC1_BTST1, {0x40, 0x1F, 0x1F, 0x2C});
            _send_command(AC073TC1_BTST2, {0x6F, 0x1F, 0x16, 0x25});
            _send_command(AC073TC1_BTST3, {0x6F, 0x1F, 0x1F, 0x22});
            _send_command(AC073TC1_IPC, {0x00, 0x04});
            _send_command(AC073TC1_PLL, {0x02});
            _send_command(AC073TC1_TSE, {0x00});
            _send_command(AC073TC1_CDI, {0x3F});
            _send_command(AC073TC1_TCON, {0x02, 0x00});
            _send_command(AC073TC1_TRES, {0x03, 0x20, 0x01, 0xE0}); // Width=800 (0x0320), Height=480 (0x01E0)
            _send_command(AC073TC1_VDCS, {0x1E});
            _send_command(AC073TC1_T_VDCS, {0x00});
            _send_command(AC073TC1_AGID, {0x00});
            _send_command(AC073TC1_PWS, {0x2F});
            _send_command(AC073TC1_CCSET, {0x00});
            _send_command(AC073TC1_TSSET, {0x00});

        } catch (const std::runtime_error& e) {
            std::cerr << "Error during Inky setup: " << e.what() << std::endl;
            // Clean up dynamically allocated resources on error
            delete gpio_dc_;
            delete gpio_reset_;
            delete gpio_busy_;
            delete spi_bus_;
            gpio_dc_ = nullptr;
            gpio_reset_ = nullptr;
            gpio_busy_ = nullptr;
            spi_bus_ = nullptr;
            _gpio_setup = false; // Ensure setup flag is reset
        }
    }
}

// Destructor to clean up allocated resources
Inky::~Inky() {
    delete gpio_dc_;
    delete gpio_reset_;
    delete gpio_busy_;
    delete spi_bus_;
    // delete i2c_bus_; // Uncomment if I2C is implemented
}

// Busy wait function
void Inky::_busy_wait(double timeout_seconds) {
    // Convert seconds to microseconds for usleep
    long timeout_us = static_cast<long>(timeout_seconds * 1000000);
    long start_time_us = static_cast<long>(time(NULL) * 1000000);

    // The Inky busy pin is active LOW. We wait until it goes HIGH (meaning not busy).
    // The datasheet states: "When Busy is low, the operation of chip should not be interrupted"
    // So, we loop while busy pin is LOW (busy).
    while (gpio_busy_->get_value() == false) { // Loop while busy pin is LOW (busy)
        if (static_cast<long>(time(NULL) * 1000000) - start_time_us > timeout_us) {
            std::cerr << "Busy Wait: Timed out after " << timeout_seconds << "s" << std::endl;
            return;
        }
        usleep(1000); // Sleep for 1ms to avoid busy-waiting too hard
    }
    // Small additional delay after busy goes high, as seen in some drivers.
    usleep(100);
}

// SPI write function, now handles chunking for large data transfers.
void Inky::_spi_write(bool dc, const std::vector<uint8_t>& values) {
    if (!spi_bus_ || !gpio_dc_) {
        throw std::runtime_error("SPI bus or DC GPIO not initialized for _spi_write.");
    }

    gpio_dc_->set_value(dc);    // Set Data/Command pin

    // Break down large transfers into chunks.
    // The spidev driver has a maximum transfer size per ioctl call.
    size_t total_len = values.size();
    size_t bytes_sent = 0;

    while (bytes_sent < total_len) {
        size_t chunk_len = std::min(total_len - bytes_sent, (size_t)_SPI_CHUNK_SIZE);
        std::vector<uint8_t> tx_chunk(values.begin() + bytes_sent, values.begin() + bytes_sent + chunk_len);
        std::vector<uint8_t> rx_chunk(chunk_len); // Receive buffer for the chunk

        // The SPI::transfer function will automatically assert/deassert CS0.
        spi_bus_->transfer(tx_chunk, rx_chunk);
        bytes_sent += chunk_len;
    }
}

// Send command function
void Inky::_send_command(uint8_t command, const std::vector<uint8_t>& data) {
    _spi_write(_SPI_COMMAND_MODE, {command});
    if (!data.empty()) {
        _send_data(data);
    }
}

// Send data function
void Inky::_send_data(const std::vector<uint8_t>& data) {
    _spi_write(_SPI_DATA_MODE, data);
}

// Sets a single pixel in the display buffer.
void Inky::set_pixel(int x, int y, uint8_t v) {
    // Ensure coordinates are within display bounds.
    if (x >= 0 && x < cols_ && y >= 0 && y < rows_) {
        buf_[y][x] = v & 0x07; // Mask to ensure only valid 4-bit color (0-7) is set.
    } else {
        std::cerr << "Warning: Attempted to set pixel out of bounds: (" << x << ", " << y << ")" << std::endl;
    }
}

// Shows the content of the buffer on the display.
void Inky::show(bool busy_wait) {
    setup(); // Ensure display is set up before showing

    // Implement image processing (flipping, rotation) similar to Python driver.
    // For this e-paper display (AC073TC1A), the Python driver typically works with
    // a flat array and packs two 4-bit color values into one byte.

    // 1. Create a flattened buffer from the 2D display buffer.
    std::vector<uint8_t> flattened_buf;
    flattened_buf.reserve(rows_ * cols_);
    // Apply horizontal/vertical flip or rotation if enabled.
    // For simplicity, we'll assume no flipping/rotation for now,
    // as it complicates direct buffer access. If needed, implement
    // numpy.fliplr, numpy.flipud, numpy.rot90 equivalents here.
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            flattened_buf.push_back(buf_[y][x]);
        }
    }

    // 2. Pack two 4-bit color values into one 8-bit byte.
    // buf = ((buf[::2] << 4) & 0xF0) | (buf[1::2] & 0x0F) from Python.
    std::vector<uint8_t> packed_buf;
    packed_buf.reserve(flattened_buf.size() / 2);
    for (size_t i = 0; i < flattened_buf.size(); i += 2) {
        uint8_t val1 = flattened_buf[i];
        uint8_t val2 = (i + 1 < flattened_buf.size()) ? flattened_buf[i+1] : 0; // Handle odd length

        // Python driver's specific handling for 'CLEAN' (color 7)
        // It maps color 7 to color 1 (WHITE) before sending.
        if (val1 == CLEAN) {
            val1 = WHITE;
        }
        if (val2 == CLEAN) {
            val2 = WHITE;
        }

        uint8_t byte = ((val1 << 4) & 0xF0) | (val2 & 0x0F);
        packed_buf.push_back(byte);
    }

    // 3. Send the packed buffer to the display.
    _update(packed_buf);

    // 4. Wait for display update to complete and then power off.
    if (busy_wait) {
        _busy_wait(45.0); // Typical wait time for AC073TC1A update
        _send_command(AC073TC1_POF, {0x00}); // Power off
        _busy_wait(0.4); // Wait for power off to complete
    }
}

// Internal function to send the image buffer to the display for update.
void Inky::_update(const std::vector<uint8_t>& buf_to_send) {
    // This function is typically called internally by show().
    // It's good practice to ensure setup is done, though show() already calls it.
    setup();

    _send_command(AC073TC1_DTM, buf_to_send); // Data Transfer Mode (send the packed pixel data)

    _send_command(AC073TC1_PON); // Power ON the display
    _busy_wait(0.4); // Wait for power on sequence

    _send_command(AC073TC1_DRF, {0x00}); // Display Refresh (starts the actual update cycle)
    // The main busy_wait for refresh completion is handled in `show` after this call.
}

// Sets the border color (note: AC073TC1A might not fully support this via software).
void Inky::set_border(uint8_t colour) {
    // Inky Impressions (AC073TC1A) generally does not have a software-controlled border color
    // like some other Inky displays. The border is usually determined by
    // the hardware or the display panel itself.
    // For now, we store it, but it might not have any visible effect on this specific display.
    if (colour >= BLACK && colour <= CLEAN) {
        border_colour_ = colour;
    } else {
        std::cerr << "Warning: Invalid border colour: " << (int)colour << std::endl;
    }
}

// Copies an image's raw pixel data into the display buffer.
// Note: This is a simplified version. A full implementation would require an image library
// for resizing, color space conversion, and proper palette quantization/dithering.
void Inky::set_image(const std::vector<uint8_t>& image_data, int image_width, int image_height, float saturation) {
    if (image_width != width_ || image_height != height_) {
        std::cerr << "Warning: Image size (" << image_width << "x" << image_height
                  << ") does not match display resolution (" << width_ << "x" << height_ << "). "
                  << "Image will be cropped/padded if sizes mismatch." << std::endl;
    }

    // Copy raw image data into the buffer.
    // Assumes image_data is a flattened array of 8-bit color indices (0-7).
    // This will need to be adapted if input image is RGB or a different format.
    size_t k = 0;
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            if (k < image_data.size()) {
                buf_[y][x] = image_data[k++];
            } else {
                // If image data runs out, fill remaining with WHITE (or CLEAN)
                buf_[y][x] = WHITE;
            }
        }
    }
    // The Python `set_image` includes palette blending logic (quantization).
    // This C++ version assumes `image_data` is already indexed to the 7 display colors.
    // If not, a C++ image processing library would be needed here to perform
    // color quantization using _palette_blend.
}

// Blends saturated and desaturated palettes based on 'saturation' factor.
// Returns a flattened RGB palette (R1, G1, B1, R2, G2, B2, ...).
std::vector<uint8_t> Inky::_palette_blend(float saturation) {
    saturation = std::max(0.0f, std::min(1.0f, saturation)); // Clamp saturation between 0 and 1
    std::vector<uint8_t> palette;
    palette.reserve(8 * 3); // 8 colors, 3 bytes each (RGB)

    for (int i = 0; i < 8; ++i) { // Iterate through all 8 colors (including CLEAN)
        // Calculate blended RGB values
        int r_blended = static_cast<int>(DESATURATED_PALETTE[i].rgb[0] * (1.0 - saturation) + SATURATED_PALETTE[i].rgb[0] * saturation);
        int g_blended = static_cast<int>(DESATURATED_PALETTE[i].rgb[1] * (1.0 - saturation) + SATURATED_PALETTE[i].rgb[1] * saturation);
        int b_blended = static_cast<int>(DESATURATED_PALETTE[i].rgb[2] * (1.0 - saturation) + SATURATED_PALETTE[i].rgb[2] * saturation);

        // Ensure values are within 0-255 range
        palette.push_back(static_cast<uint8_t>(std::max(0, std::min(255, r_blended))));
        palette.push_back(static_cast<uint8_t>(std::max(0, std::min(255, g_blended))));
        palette.push_back(static_cast<uint8_t>(std::max(0, std::min(255, b_blended))));
    }

    return palette;
}
