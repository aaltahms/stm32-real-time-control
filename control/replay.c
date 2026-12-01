/* Host replay of the course controller. Output is a model trace in volts. */
#include "lab3_control.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    float plant_b = LAB3_PLANT_B;
    if (argc == 2 && strcmp(argv[1], "gain-plus-25") == 0) {
        plant_b *= 1.25f;
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [gain-plus-25]\n", argv[0]);
        return 2;
    }

    Lab3PID controller;
    Lab3_PIDReset(&controller);
    const float reference_v = Lab3_TempToVoltage(57.0f);
    float output_v = 0.0f;
    puts("elapsed_ms,reference_v,plant_v,actuator_v");
    for (unsigned step = 0; step < 100; ++step) {
        float command_v = Lab3_PIDStep(&controller, reference_v, output_v);
        printf("%u,%.6f,%.6f,%.6f\n", step * LAB3_SAMPLE_MS,
               reference_v, output_v, command_v);
        output_v = LAB3_PLANT_A * output_v + plant_b * command_v;
    }
    return 0;
}
