/*
 * SVPWM.h
 *
 *  Created on: Oct 15, 2025
 *      Author: markus
 */

#ifndef INC_SVPWM_H_
#define INC_SVPWM_H_


#include "stm32f1xx_hal.h"

#include <stdint.h>

/**
 * @brief Q15 fixed-point data type.
 * Represents a signed 16-bit fractional number.
 * The range is from -1.0 (0x8000) to +0.99997 (0x7FFF).
 */
typedef int16_t q15_t;

/**
 * @brief Unsigned 16-bit integer representing an angle.
 * 0 maps to 0 degrees.
 * 65535 maps to 360 degrees.
 */
typedef uint16_t uint16_angle_t;


typedef struct
{
	// this will be the increment of the angle per update
	// and will define the electrical speed
	uint16_t angleSpeed;

	// this is a value which i divide with, so it should not be too high
	// for now don't use
	uint16_t mod;

	uint16_angle_t angle;
	// this will be the current angle and will never go over 60 degrees or
	// 10_923 which is well below the max of 65_536
	uint16_t sector;

	uint16_t PWM_T;
	uint16_t arr; // this will be 3600-1

	uint16_t CCR1; // they will hold the CCR values
	uint16_t CCR2;
	uint16_t CCR3;

}SV_t;

// Declare the external sine lookup table.
extern const q15_t sine_lookup_table_60_deg[171];

/**
 * @brief Calculates the duty cycles for a three-phase inverter using Space Vector Modulation.
 *
 * @param angle The input angle (0-65535 representing 0-360 degrees).
 * @param T The modulation index in Q15 format (0 to 32767).
 * @param Ta Pointer to store the duty cycle for phase A (Q15).
 * @param Tb Pointer to store the duty cycle for phase B (Q15).
 * @param Tc Pointer to store the duty cycle for phase C (Q15).
 */
void calculate_svm_duty_cycles(SV_t* svpwm);

#endif /* INC_SVPWM_H_ */
