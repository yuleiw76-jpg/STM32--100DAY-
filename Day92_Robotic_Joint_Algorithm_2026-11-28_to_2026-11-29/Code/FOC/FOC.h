#ifndef FOC_H
#define FOC_H

#include "sys.h"
#include "tim.h"

#include "app.h"

typedef struct
{
  float angle;
  int Encoder_Overflow_count;
  int foc_start_flag;
  float motor_pos;
  float last_pos;
  u16 debug_tim4cnt;
}motor_foc;


#define _PWM_RANGE 8400.0f
extern motor_foc myFOC;

void foc_rotor_align(void);
void Clarke_n_Park(void);
void id_iq_LPF(void);
void FOC_SVPWM(float Uq, float Ud, float angle);


#endif
