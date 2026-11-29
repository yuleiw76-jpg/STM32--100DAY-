#ifndef __PID_H
#define __PID_H	 
#include "sys.h"

typedef struct 
{
	float dt;//pid更新频率
    float err_last_last;//上上次的误差 
    float err_last;		//上次的误差
    float err;			//本次的误差
	float Integral_err;
	float P;			//参数P
	float I; 			//参数I
	float D;	 		//参数D
	float out;			//输出值
	float aim;			//期望值
	
}PID;

extern PID _Id,_Iq;

void current_loop_pid_ParamInit(void);
float pid_control(PID *pid,float now_);

		 				    
#endif
