#pragma once
void setup_measurement();
void measure();
void timed_measure();

// single-sensor helpers (measure.ino)
void measure_bme();
void measure_light();
void measure_co2_start();
void measure_co2_finish();
void measure_co2_shutdown();
void wait_for_sps();
bool measure_pm();
void measure_pm_shutdown();
void print_readings();
