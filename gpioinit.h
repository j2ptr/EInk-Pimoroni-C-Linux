#include <gpiod.h>
#include <linux/spi/spidev.h>
#include <linux/i2c-dev.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdint>

class GPIO {
public:
    GPIO(const std::string& chipname, unsigned int line_num, bool output);
    ~GPIO();
    void set_value(bool value);
    bool get_value();

private:
    gpiod_chip* chip_;
    gpiod_line* line_;
};

class SPI {
public:
    SPI(const std::string& device, uint32_t speed = 5000000, uint8_t mode = SPI_MODE_0);
    ~SPI();
    void transfer(const std::vector<uint8_t>& tx, std::vector<uint8_t>& rx);

private:
    int fd_;
};

class I2C {
public:
    I2C(const std::string& device, uint8_t address);
    ~I2C();
    void write_data(const std::vector<uint8_t>& data);
    void read_data(std::vector<uint8_t>& buffer);

private:
    int fd_;
};