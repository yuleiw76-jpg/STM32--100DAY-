#include "pid_p.h"
 
PID _pos;
/* 调试时允许的最大输出电压 */
#define V_lim 10

void position_loop_pid_ParamInit()
{
	_pos.dt=0.001;
	
	_pos.err_last_last=0;
	_pos.err_last=0;
	_pos.err=0;
	_pos.out=0;
	_pos.Integral_err=0;
	
	_pos.P=7;
	_pos.I=3;
	_pos.D=0.4;
	_Id.aim=0;

}

//dt是pid频率
float pid_control_pos(PID *pid,float now_)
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

