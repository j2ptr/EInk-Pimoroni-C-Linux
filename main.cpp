#include <iostream>
#include <vector>
#include <stdexcept>
#include <array>
#include <thread> // For std::this_thread::sleep_for
#include <chrono> // For std::chrono::milliseconds

#include "inky_ac073tc1a.h"

// Simple function to create a test pattern
void createTestPattern(Inky& inky_display) {
    int width = 800;
    int height = 480;

    // Fill with a gradient of colors
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t color_index = (x / (width / 7) + y / (height / 7)) % 7; // Cycle through 7 colors
            inky_display.set_pixel(x, y, color_index);
        }
    }

    // Draw some lines in specific colors
    for (int i = 0; i < width; i += 20) {
        inky_display.set_pixel(i, height / 2, BLACK);
    }
    for (int i = 0; i < height; i += 20) {
        inky_display.set_pixel(width / 2, i, RED);
    }

    // Draw a rectangle
    for (int y = 50; y < 150; ++y) {
        for (int x = 50; x < 250; ++x) {
            inky_display.set_pixel(x, y, BLUE);
        }
    }
}

int main() {
    try {
        // Create an Inky object with default pin assignments
        // (CS=8, DC=22, RESET=27, BUSY=17)
        Inky inky_display;

        std::cout << "Inky display object created. Starting setup..." << std::endl;
        inky_display.setup(); // This will also perform the initial display reset and commands
        std::cout << "Inky setup complete." << std::endl;

        std::cout << "Creating test pattern..." << std::endl;
        createTestPattern(inky_display);
        std::cout << "Test pattern created. Showing on display..." << std::endl;

        inky_display.show(true); // Show the content on the display, and wait for it to finish
        std::cout << "Display updated. Program finished." << std::endl;

    } catch (const std::runtime_error& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1; // Indicate error
    } catch (...) {
        std::cerr << "An unknown fatal error occurred." << std::endl;
        return 1;
    }

    return 0; // Indicate success
}
