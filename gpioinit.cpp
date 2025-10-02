#include "gpioinit.h"
#include <iostream>
#include <string.h> // For strerror
#include <errno.h>    // For errno

GPIO::GPIO(const std::string& chipname, unsigned int line_num, bool output) {
    chip_ = gpiod_chip_open_by_name(chipname.c_str());
    if (!chip_) {
        std::string error_msg = "Failed to open GPIO chip '";
        error_msg += chipname;
        error_msg += "': ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }

    line_ = gpiod_chip_get_line(chip_, line_num);
    if (!line_) {
        std::string error_msg = "Failed to get GPIO line ";
        error_msg += std::to_string(line_num);
        error_msg += ": ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }

    int ret = output ?
        gpiod_line_request_output(line_, "driver", 0) :
        gpiod_line_request_input(line_, "driver");

    if (ret < 0) {
        std::string error_msg = "Failed to request GPIO line ";
        error_msg += std::to_string(line_num);
        error_msg += ": ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }
}

GPIO::~GPIO() {
    if (line_) gpiod_line_release(line_);
    if (chip_) gpiod_chip_close(chip_);
}

void GPIO::set_value(bool value) {
    gpiod_line_set_value(line_, value ? 1 : 0);
}

bool GPIO::get_value() {
    return gpiod_line_get_value(line_);
}

// --- SPI ---
SPI::SPI(const std::string& device, uint32_t speed, uint8_t mode) {
    fd_ = open(device.c_str(), O_RDWR);
    if (fd_ < 0) {
        std::string error_msg = "Failed to open SPI device '";
        error_msg += device;
        error_msg += "': ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }

    if (ioctl(fd_, SPI_IOC_WR_MODE, &mode) < 0) {
        std::string error_msg = "Failed to set SPI mode: ";
        error_msg += strerror(errno);
        close(fd_);
        throw std::runtime_error(error_msg);
    }

    if (ioctl(fd_, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
        std::string error_msg = "Failed to set SPI speed: ";
        error_msg += strerror(errno);
        close(fd_);
        throw std::runtime_error(error_msg);
    }
}

SPI::~SPI() {
    if (fd_ >= 0) close(fd_);
}

void SPI::transfer(const std::vector<uint8_t>& tx, std::vector<uint8_t>& rx) {
    if (rx.size() != tx.size()) rx.resize(tx.size());

    spi_ioc_transfer tr = {
        .tx_buf = reinterpret_cast<unsigned long>(tx.data()),
        .rx_buf = reinterpret_cast<unsigned long>(rx.data()),
        .len = static_cast<uint32_t>(tx.size()),
        .speed_hz = 0, // Use the default speed set in constructor
        .delay_usecs = 0,
        .bits_per_word = 8,
    };

    if (ioctl(fd_, SPI_IOC_MESSAGE(1), &tr) < 0) {
        std::string error_msg = "SPI transfer failed: ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }
}

// --- I2C ---
I2C::I2C(const std::string& device, uint8_t address) {
    fd_ = open(device.c_str(), O_RDWR);
    if (fd_ < 0) {
        std::string error_msg = "Failed to open I2C device '";
        error_msg += device;
        error_msg += "': ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }

    if (ioctl(fd_, I2C_SLAVE, address) < 0) {
        std::string error_msg = "Failed to set I2C address 0x";
        char hex_addr[3];
        sprintf(hex_addr, "%02X", address);
        error_msg += hex_addr;
        error_msg += ": ";
        error_msg += strerror(errno);
        close(fd_);
        throw std::runtime_error(error_msg);
    }
}

I2C::~I2C() {
    if (fd_ >= 0) close(fd_);
}

void I2C::write_data(const std::vector<uint8_t>& data) {
    if (write(fd_, data.data(), data.size()) != (ssize_t)data.size()) {
        std::string error_msg = "I2C write failed: ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }
}

void I2C::read_data(std::vector<uint8_t>& buffer) {
    if (read(fd_, buffer.data(), buffer.size()) != (ssize_t)buffer.size()) {
        std::string error_msg = "I2C read failed: ";
        error_msg += strerror(errno);
        throw std::runtime_error(error_msg);
    }
}
