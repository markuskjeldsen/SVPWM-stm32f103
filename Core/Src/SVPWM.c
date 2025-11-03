/*
 * SVPWM.c
 *
 *  Created on: Oct 15, 2025
 *      Author: markus
 */


#include "SVPWM.h"

// Constants for angle calculations. 65536 represents 360 degrees.
#define ANGLE_60_DEG  (65536 / 6)  // 10922
#define ANGLE_120_DEG (65536 / 3)  // 21845
#define ANGLE_180_DEG (65536 / 2)  // 32768
#define ANGLE_240_DEG (65536 * 2 / 3) // 43690
#define ANGLE_300_DEG (65536 * 5 / 6) // 54613
#define Q15_ONE 32767

/**
 * @brief Performs Q15 multiplication: (a * b) >> 15.
 */
static inline q15_t q15_mul(q15_t a, q15_t b) {
    return (q15_t)(((int32_t)a * (int32_t)b) >> 15);
}

/**
 * @brief Looks up the sine value for an angle between 0 and 60 degrees.
 * @param angle_in_sector An angle scaled to the range 0-10922.
 * @return The sine of the angle in Q15 format.
 */
static q15_t sine_lookup_q15(uint16_t angle_in_sector) {
    // Scale the angle (0-10922) to a lookup table index (0-170)
    uint32_t index = ((uint32_t)angle_in_sector * 170) / ANGLE_60_DEG;
    return sine_lookup_table_60_deg[index];
}

void calculate_svm_duty_cycles(SV_t* svpwm) {


	svpwm->angle = svpwm->angle + svpwm->angleSpeed;
	if(svpwm->angle > ANGLE_60_DEG ){ // if angle is more than one sector ((1<<16)/6)
		svpwm->angle = svpwm->angle - ANGLE_60_DEG;
		// if the angle is more than that then we are in the next sector,
		//and then sector is also checked if it has passed max

		svpwm->sector = (svpwm->sector + 1) %6; // advance and clamp
	}


    // --- T1 and T2 calculation ---
    // angle_t1 corresponds to (pi/3 - angle_in_sector)
    uint16_angle_t angle_t1 = ANGLE_60_DEG - svpwm->angle;

    q15_t sin_angle_t1 = sine_lookup_q15(angle_t1);
    q15_t sin_angle_t2 = sine_lookup_q15(svpwm->angle);

    // if i want to modulate i would multiply T1 and T2 with a factor m<1 which will result in more zero time
    q15_t T1 = q15_mul(svpwm->mod, sin_angle_t1);
    q15_t T2 = q15_mul(svpwm->mod, sin_angle_t2);

    q15_t T0 = Q15_ONE - T1 - T2; // Assuming T is normalized to 1.0 (32767) for T0 calculation.
                                // If T can vary, T0 = T - T1 - T2;

    q15_t T0_half = T0 >> 1;


    int32_t Ta=0, Tb=0, Tc=0;
    // --- Determine duty cycles based on sector ---
    switch (svpwm->sector) {
        case 1:
            Ta = T1 + T2 + T0_half;
            Tb = T2 + T0_half;
            Tc = T0_half;
            break;
        case 2:
        	Ta = T1 + T0_half;
        	Tb = T1 + T2 + T0_half;
        	Tc = T0_half;
            break;
        case 3:
        	Ta = T0_half;
        	Tb = T1 + T2 + T0_half;
        	Tc = T2 + T0_half;
            break;
        case 4:
        	Ta = T0_half;
        	Tb = T1 + T0_half;
        	Tc = T1 + T2 + T0_half;
            break;
        case 5:
        	Ta = T2 + T0_half;
        	Tb = T0_half;
        	Tc = T1 + T2 + T0_half;
            break;
        case 0: // due to how modulus works this is sector 6
        	Ta = T1 + T2 + T0_half;
        	Tb = T0_half;
        	Tc = T1 + T0_half;
            break;
    }

    uint32_t ccr1 = (uint32_t)((uint32_t)Ta * (uint32_t)svpwm->arr)/ Q15_ONE;
    uint32_t ccr2 = (uint32_t)((uint32_t)Tb * (uint32_t)svpwm->arr)/ Q15_ONE;
    uint32_t ccr3 = (uint32_t)((uint32_t)Tc * (uint32_t)svpwm->arr)/ Q15_ONE;

    svpwm->CCR1 = ccr1;
    svpwm->CCR2 = ccr2;
	svpwm->CCR3 = ccr3;
}
