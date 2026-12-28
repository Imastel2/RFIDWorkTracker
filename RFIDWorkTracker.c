#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "pico/cyw43_arch.h"

// SPI Defines
// We are going to use SPI 0, and allocate it to the following GPIO pins
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define SPI_PORT spi0
#define PIN_MISO 16
#define PIN_CS   17
#define PIN_SCK  18
#define PIN_MOSI 19

void printDuration(const char *label, int64_t durationUs) {
    int64_t elapsedSeconds = durationUs / 1000000;
    int hours = elapsedSeconds / 3600;
    int minutes = (elapsedSeconds % 3600) / 60;
    int seconds = elapsedSeconds % 60;

    printf("%s: %02d:%02d:%02d\n", label, hours, minutes, seconds);
}


int main()
{
    stdio_init_all();

    // Initialise the Wi-Fi chip
    if (cyw43_arch_init()) {
        printf("Wi-Fi init failed\n");
        return -1;
    }

    // SPI initialisation. This example will use SPI at 1MHz.
    spi_init(SPI_PORT, 1000*1000);
    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_CS,   GPIO_FUNC_SIO);
    gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    
    // Chip select is active-low, so we'll initialise it to a driven-high state
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_put(PIN_CS, 1);
    // For more examples of SPI use see https://github.com/raspberrypi/pico-examples/tree/master/spi

    bool clockedIn = false;
    // absolute_time_t: data type provided by Pico SDK for representing timestamps from
    // its monotonic system timer
    absolute_time_t clockInTime;
    int64_t totalElapsedUs = 0;
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
    // tracks when we last reported the current session duration
    absolute_time_t lastUpdateTime = get_absolute_time();

    while (true) {
        int command = getchar_timeout_us(0);

        if (command == 's') {
            if (clockedIn == false) {
                clockedIn = true;

                // capture the clock in timestamp
                clockInTime = get_absolute_time();
                lastUpdateTime = clockInTime;
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
                printf("Clocked IN\n");
            }
            else {
                clockedIn = false;
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);

                // gets the timestamp of the clock out time
                absolute_time_t clockOutTime = get_absolute_time();

                // absolute_time_diff_us() is provided by pico SDK
                // it calculates elapsed time = End time - Start time
                // assign it a 64 bit integer, 32 bit integer can only hold ~35 minutes while
                // 64 can hold 292,000 years
                int64_t elapsedUs = absolute_time_diff_us(clockInTime, clockOutTime);
                totalElapsedUs += elapsedUs;

                // displays an integer with at least two digits, with 0s for padding
                printDuration("Session duration", elapsedUs);
                printDuration("Total work time", totalElapsedUs);
                printf("Clocked OUT\n");
            }
        }

        if (clockedIn) {
            absolute_time_t now = get_absolute_time();
            if (absolute_time_diff_us(lastUpdateTime, now) >= 1000000) {
                lastUpdateTime = now;
                int64_t currentElapsedUs = absolute_time_diff_us(clockInTime, now);
                printDuration("Current session", currentElapsedUs);
            }
        }
        sleep_ms(10);
    }
}
