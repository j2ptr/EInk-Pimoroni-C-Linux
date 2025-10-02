#include <iostream>
#include <vector>
#include <stdexcept>
#include <chrono>   // For std::chrono::milliseconds
#include <thread>   // For std::this_thread::sleep_for
#include <unistd.h> // For usleep

#include "gpioinit.h" // Include your custom GPIO, SPI, I2C wrappers

// Define the pin numbers used by the Inky display.
// These should match the values in inky_ac073tc1a.h's default defines.
#define DEBUG_CS_PIN    8  // BCM 8 (SPI0 CS0)
#define DEBUG_DC_PIN    15 // BCM 22
#define DEBUG_RESET_PIN 27 // BCM 27
#define DEBUG_BUSY_PIN  17 // BCM 17

int main() {
    std::cout << "--- GPIO Pin Debug Program ---" << std::endl;
    std::cout << "Attempting to test GPIO pins: CS=" << DEBUG_CS_PIN
              << ", DC=" << DEBUG_DC_PIN << ", RESET=" << DEBUG_RESET_PIN
              << ", BUSY=" << DEBUG_BUSY_PIN << std::endl << std::endl;

    // Test CS Pin (Output)
    try {
        std::cout << "Testing CS Pin (BCM " << DEBUG_CS_PIN << "):" << std::endl;
        GPIO gpio_cs("gpiochip0", DEBUG_CS_PIN, true); // True for output
        std::cout << "  CS Pin opened successfully." << std::endl;
        gpio_cs.set_value(true); // Set high (inactive)
        std::cout << "  CS Pin set to HIGH (inactive)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_cs.set_value(false); // Set low (active)
        std::cout << "  CS Pin set to LOW (active)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_cs.set_value(true); // Set high again
        std::cout << "  CS Pin set back to HIGH." << std::endl;
        std::cout << "  CS Pin test complete." << std::endl << std::endl;
    } catch (const std::runtime_error& e) {
        std::cerr << "  ERROR: CS Pin BCM " << DEBUG_CS_PIN << " - " << e.what() << std::endl << std::endl;
        // Do not exit, continue to test other pins
    }

    // Test DC Pin (Output)
    try {
        std::cout << "Testing DC Pin (BCM " << DEBUG_DC_PIN << "):" << std::endl;
        GPIO gpio_dc("gpiochip0", DEBUG_DC_PIN, true); // True for output
        std::cout << "  DC Pin opened successfully." << std::endl;
        gpio_dc.set_value(false); // Set low (command mode)
        std::cout << "  DC Pin set to LOW (Command Mode)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_dc.set_value(true); // Set high (data mode)
        std::cout << "  DC Pin set to HIGH (Data Mode)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_dc.set_value(false); // Set low again
        std::cout << "  DC Pin set back to LOW." << std::endl;
        std::cout << "  DC Pin test complete." << std::endl << std::endl;
    } catch (const std::runtime_error& e) {
        std::cerr << "  ERROR: DC Pin BCM " << DEBUG_DC_PIN << " - " << e.what() << std::endl << std::endl;
    }

    // Test RESET Pin (Output)
    try {
        std::cout << "Testing RESET Pin (BCM " << DEBUG_RESET_PIN << "):" << std::endl;
        GPIO gpio_reset("gpiochip0", DEBUG_RESET_PIN, true); // True for output
        std::cout << "  RESET Pin opened successfully." << std::endl;
        gpio_reset.set_value(true); // Set high (inactive)
        std::cout << "  RESET Pin set to HIGH (inactive)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_reset.set_value(false); // Set low (active reset)
        std::cout << "  RESET Pin set to LOW (active reset)." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        gpio_reset.set_value(true); // Set high again
        std::cout << "  RESET Pin set back to HIGH." << std::endl;
        std::cout << "  RESET Pin test complete." << std::endl << std::endl;
    } catch (const std::runtime_error& e) {
        std::cerr << "  ERROR: RESET Pin BCM " << DEBUG_RESET_PIN << " - " << e.what() << std::endl << std::endl;
    }

    // Test BUSY Pin (Input)
    try {
        std::cout << "Testing BUSY Pin (BCM " << DEBUG_BUSY_PIN << "):" << std::endl;
        GPIO gpio_busy("gpiochip0", DEBUG_BUSY_PIN, false); // False for input
        std::cout << "  BUSY Pin opened successfully." << std::endl;
        bool value = gpio_busy.get_value();
        std::cout << "  BUSY Pin current value: " << (value ? "HIGH" : "LOW") << std::endl;
        std::cout << "  BUSY Pin test complete." << std::endl << std::endl;
    } catch (const std::runtime_error& e) {
        std::cerr << "  ERROR: BUSY Pin BCM " << DEBUG_BUSY_PIN << " - " << e.what() << std::endl << std::endl;
    }

    std::cout << "--- Debug Program Finished ---" << std::endl;
    std::cout << "If you see 'ERROR' messages, those pins are likely causing the issue." << std::endl;
    std::cout << "Possible reasons: incorrect BCM pin number, pin already in use by another program/overlay." << std::endl;

    return 0;
}