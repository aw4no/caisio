// Pretend ESP32 pin driver: drive strength does nothing on a computer.
#pragma once
typedef int gpio_num_t; typedef enum { GPIO_DRIVE_CAP_0, GPIO_DRIVE_CAP_1, GPIO_DRIVE_CAP_2, GPIO_DRIVE_CAP_3 } gpio_drive_cap_t;
inline void gpio_set_drive_capability(gpio_num_t, gpio_drive_cap_t) {}
