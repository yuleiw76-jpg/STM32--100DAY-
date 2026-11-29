#include "pid.h"
 
PID _Id,_Iq;
/* 调试时允许的最大输出电压 */
#define V_lim 24

void current_loop_pid_ParamInit()
{
	_Id.dt=0.001;
	_Iq.dt=0.001;
	
	_Id.err_last_last=0;
	_Id.err_last=0;
	_Id.err=0;
	_Id.out=0;
	_Id.Integral_err=0;
	
	_Iq.err_last_last=0;
	_Iq.err_last=0;
	_Iq.err=0;
	_Iq.out=0;
	_Iq.Integral_err=0;
	
	
	_Id.P=0.2;
	_Id.I=170;
	_Id.D=0;
	_Id.aim=0;
	
	_Iq.P=0.05;
	_Iq.I=200;
	_Iq.D=0;
	_Iq.aim=0.1;
}

//dt是pid周期
float pid_control(PID *pid,float now_)
{	 
	float off_cal;
	pid->err_last_last=pid->err_last;	//更新上上次的误差
	pid->err_last=pid->err;			//更新上次的误差
	pid->err=(pid->aim - now_);		//更新本次误差

	pid->Integral_err += pid->err;

	pid->Integral_err = pid->Integral_err<12?pid->Integral_err:12;	//对输出值进行限幅 电压最大值的1/2
	pid->Integral_err = pid->Integral_err>-12?pid->Integral_err:-12;

	off_cal = pid->P * pid->err
					+ pid->I * pid->Integral_err * pid->dt
					+ pid->D * (pid->err - pid->err_last) / pid->dt;  //位置式PID的公式

	pid->out= off_cal; 			//得到输出值

	pid->out = pid->out<V_lim?pid->out:V_lim;	//对输出值进行限幅
	pid->out = pid->out>-V_lim?pid->out:-V_lim;


	return pid->out;				//输出out
}

