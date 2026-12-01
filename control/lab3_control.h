#ifndef LAB3_CONTROL_H
#define LAB3_CONTROL_H

/* Pure controller/model functions; voltage-domain error, as in LabVIEW.
 * Ti and Td are specified in minutes and converted to seconds exactly once.
 * Plant coefficients retain the provided Lab 3 starter approximation.
 */
#define LAB3_SAMPLE_MS       200u
#define LAB3_KC              5.169f
#define LAB3_TI_MIN          0.009f
#define LAB3_TD_MIN          0.002f
#define LAB3_PLANT_A         0.904837f
#define LAB3_PLANT_B         0.119217f
#define LAB3_INPUT_MIN_V     0.0f
#define LAB3_INPUT_MAX_V     10.0f
#define LAB3_SP_MIN_C        30.0f
#define LAB3_SP_MAX_C        80.0f

typedef struct {
    float integral;
    float previous_error;
    unsigned int initialized;
} Lab3PID;

static inline float Lab3_Clamp(float x, float low, float high)
{
    return x < low ? low : (x > high ? high : x);
}

/* These are the starter project's two independent fitted conversions.
 * They are not exact inverses; a temperature SP of 52 C corresponds to
 * about 6.2855 V and an indicated steady temperature of about 51.55 C.
 */
static inline float Lab3_TempToVoltage(float temp)
{
    return -0.0015f * temp * temp + 0.3319f * temp - 6.9173f;
}

static inline float Lab3_VoltageToTemp(float volt)
{
    return 0.3053f * volt * volt + 2.2602f * volt + 25.287f;
}

static inline void Lab3_PIDReset(Lab3PID *pid)
{
    pid->integral = 0.0f;
    pid->previous_error = 0.0f;
    pid->initialized = 0u;
}

static inline float Lab3_PIDStep(Lab3PID *pid, float reference_v, float measured_v)
{
    const float ts = (float)LAB3_SAMPLE_MS / 1000.0f;
    const float ki = LAB3_KC * ts / (60.0f * LAB3_TI_MIN);
    const float kd = LAB3_KC * (60.0f * LAB3_TD_MIN) / ts;
    float error = reference_v - measured_v;
    float candidate_i = pid->integral + ki * error;
    float derivative;
    float raw;
    if (pid->initialized == 0u) {
        pid->previous_error = error; /* Avoid a derivative impulse on mode entry. */
        pid->initialized = 1u;
    }
    derivative = kd * (error - pid->previous_error);
    raw = LAB3_KC * error + candidate_i + derivative;

    /* Conditional integration: retain the previous integral if this update
     * would drive an already saturated output farther beyond its limit.
     * The actuator still receives the clipped requested output this sample.
     */
    if (!((raw > LAB3_INPUT_MAX_V && error > 0.0f) ||
          (raw < LAB3_INPUT_MIN_V && error < 0.0f))) {
        pid->integral = candidate_i;
    }
    pid->previous_error = error;
    return Lab3_Clamp(raw, LAB3_INPUT_MIN_V, LAB3_INPUT_MAX_V);
}

static inline float Lab3_PlantStep(float previous_output_v, float input_v)
{
    return LAB3_PLANT_A * previous_output_v + LAB3_PLANT_B * input_v;
}
#endif
