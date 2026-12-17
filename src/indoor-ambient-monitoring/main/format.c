#include <stdio.h>

#include "format.h"

void format_value(float value, char *output, size_t output_size) {
  snprintf(output, output_size, "%.4f", (double)value);
}

void format_temperature(float temperature, char *output, size_t output_size) {
  snprintf(output, output_size, "%.1f C", (double)temperature);
}

void format_pressure(float pressure_inhg, char *output, size_t output_size) {
  snprintf(output, output_size, "%.1f inHg", (double)pressure_inhg);
}

void format_humidity(float humidity, char *output, size_t output_size) {
  snprintf(output, output_size, "%.1f %%", (double)humidity);
}
