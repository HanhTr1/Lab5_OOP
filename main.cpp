#include <cstdio>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

class GPIOPin {
public:
    GPIOPin(int pin, bool input = true, bool pullup = true, bool invert = false);
    GPIOPin(const GPIOPin &) = delete;
    ~GPIOPin();

    [[nodiscard]] bool read();
    void write(bool value) ;
    explicit operator bool();

private:
    static uint32_t pins_in_use;
    int m_pin;
    bool m_is_input;
    bool m_dormant;
};


uint32_t GPIOPin::pins_in_use = 0;

GPIOPin::GPIOPin(int pin, bool input, bool pullup, bool invert)
    : m_pin(pin), m_is_input(input), m_dormant(false)
{
    if (pin < 0 || pin >= 32) {
        m_dormant = true;
        return;
    }

    uint32_t mask = 1u << m_pin;
    if (pins_in_use & mask) {
        m_dormant = true;
        return;
    }

    pins_in_use |= mask;

    gpio_init(m_pin);
    if (input) {
        gpio_set_dir(m_pin, GPIO_IN);
    } else {
        gpio_set_dir(m_pin, GPIO_OUT);
    }


    if (input && pullup) {
        gpio_pull_up(m_pin);
    }

    if (invert) {
        if (input)
            gpio_set_inover(m_pin, GPIO_OVERRIDE_INVERT);
        else
            gpio_set_outover(m_pin, GPIO_OVERRIDE_INVERT);
    }
}

GPIOPin::~GPIOPin()
{
    if (!m_dormant) {
        pins_in_use &= ~(1u << m_pin);
    }
}

bool GPIOPin::read()
{
    if (m_dormant || !m_is_input) {
        return false;
    }
    return gpio_get(m_pin);
}

void GPIOPin::write(bool value)
{
    if (m_dormant || m_is_input) {
        return;
    }
    gpio_put(m_pin, value);
}

GPIOPin::operator bool()
{
    return !m_dormant;
}
class ButtonLedPair {
public:
    ButtonLedPair(int button, int led)
        : m_button(button,true,true, true),
          m_led(led,false, false, false),
          m_was_pressed(false),
          m_led_on(false),
          m_release_time(0) {}

    void update() {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        bool pressed = m_button.read();

        if (pressed) {
            m_led.write(true);
            m_was_pressed = true;
            m_led_on = true;
        } else {
            if (m_was_pressed) {
                m_release_time = now;
                m_was_pressed = false;
            }

            if (m_led_on && (now - m_release_time >= 1000)) {
                m_led.write(false);
                m_led_on = false;
            }
        }
    }

private:
    GPIOPin m_button;
    GPIOPin m_led;
    bool m_was_pressed;
    bool m_led_on;
    uint32_t m_release_time;
};

int main() {
    stdio_init_all();
    /*

    GPIOPin sw0(9, true, true, true);
    GPIOPin sw1(8, true, true, true);
    GPIOPin sw2(7, true, true, true);

    GPIOPin led1(22, false, false, false);
    GPIOPin led2(21, false, false, false);
    GPIOPin led3(20, false, false, false);
    */

    ButtonLedPair p1(9, 20);
    ButtonLedPair p2(8, 21);
    ButtonLedPair p3(7, 22);

    while (true) {
        p1.update();
        p2.update();
        p3.update();
        sleep_ms(10);
    }
}
