#include "convert.h"

float ctof(float celsius) {
  return celsius * 9.0F / 5.0F + 32.0F;
}

float patohpa(float pressure_pa) {
  return pressure_pa / 100.0F;
}

float patoatm(float pressure_pa) {
  return pressure_pa / 101325.0F;
}

float patombar(float pressure_pa) {
  return pressure_pa / 100.0F;
}

float patopsi(float pressure_pa) {
  return pressure_pa / 6894.757F;
}

float patoinhg(float pressure_pa) {
  return pressure_pa / 3386.389F;
}

float patommhg(float pressure_pa) {
  return pressure_pa / 133.3224F;
}
