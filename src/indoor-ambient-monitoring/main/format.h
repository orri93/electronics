#pragma once

#include <stddef.h>

void format_value(float value, char *output, size_t output_size);
void format_temperature(float temperature, char *output, size_t output_size);
void format_pressure(float pressure_inhg, char *output, size_t output_size);
void format_humidity(float humidity, char *output, size_t output_size);
