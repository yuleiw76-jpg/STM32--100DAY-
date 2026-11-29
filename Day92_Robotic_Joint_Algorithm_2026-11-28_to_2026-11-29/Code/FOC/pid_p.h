#ifndef __PID_P_H
#define __PID_P_H	 
#include "sys.h"
#include "pid.h"


extern PID _pos;

void position_loop_pid_ParamInit(void);
float pid_control_pos(PID *pid,float now_);

		 				    
#endif
