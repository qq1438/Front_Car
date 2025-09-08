#include "PID.h"
#include "clip.h"
#include <math.h>

/**
 * @brief 初始化PID控制器
 * @param PIDX PID控制器结构体指针
 * @param KP 比例系数
 * @param KI 积分系数
 * @param KD 微分系数
 * @param limit 输出限幅值
 */
void PID_Init(PID *PIDX, float e_ration,float de_ration)
{
    PIDX->KP = 0;
    PIDX->KI = 0;
    PIDX->KD = 0;
    PIDX->limit = 0;
    PIDX->last_error = 0.0f;    // 初始化上次误差为0
    PIDX->last_output = 0.0f;   // 初始化上次输出为0
    PIDX->target = 0.0f;        // 初始化目标值为0
    PIDX->llast_error = 0.0f;
    PIDX->Integral_error = 0.0f;
    PIDX->e_ration = e_ration;
    PIDX->de_ration = de_ration;
}

/**
 * @brief 位置式PID控制
 * @param PIDX PID控制器结构体指针
 * @param Value 当前测量值
 * @return 经过限幅后的控制输出
 */
float PID_Position(PID *PIDX, float Value)
{
    float error = PIDX->target - Value;         // 计算当前误差
    float derror = error - PIDX->last_error;    // 计算误差变化率
    // 计算PID输出：比例项 + 微分项
    float output = PIDX->KP * error + 
                  PIDX->KD * derror;
    
    PIDX->last_error = error;  // 更新上次误差
    
    // 返回经过限幅后的输出
    return fclip(output, -PIDX->limit, PIDX->limit);
}

/**
 * @brief 增量式PID控制
 * @param PIDX PID控制器结构体指针
 * @param Value 当前测量值
 * @return 经过限幅后的控制输出
 */
float PID_Incream(PID *PIDX, float Value)
{
    float error = PIDX->target - Value;         // 计算当前误差
    float derror = error - PIDX->last_error;    // 计算误差变化率
    // 计算PID输出：比例项 + 积分项 + 上次输出
    float output = PIDX->KP * derror +  PIDX->KI * error + PIDX->KD * (error - 2 * PIDX->last_error + PIDX->llast_error) +PIDX->last_output;
    
    output = fclip(output, -PIDX->limit, PIDX->limit);

    PIDX->last_error = error;   // 更新上次误差
    PIDX->last_output = output; // 更新上次输出
    PIDX->llast_error = PIDX->last_error;
    // 返回经过限幅后的输出
    return output;
}

int PID_Incream_IMU(PID *PIDX, float Value)
{
    float accz = imu660ra_acc_z - 4092 > 0 ? imu660ra_acc_z - 4092 : 0;
    float error = PIDX->target - Value;         // 计算当前误差
    float derror = error - PIDX->last_error;    // 计算误差变化率
    float output = PIDX->KP * derror +  PIDX->KI * error - PIDX->KD * fabs(accz) +PIDX->last_output;
    output = fclip(output, -PIDX->limit, PIDX->limit);
    PIDX->last_error = error;   // 更新上次误差
    PIDX->last_output = output; // 更新上次输出
    PIDX->llast_error = PIDX->last_error;
    // 返回经过限幅后的输出
    return (int)output;
}

int angle_pid(PID *PIDX,float Value){
    float error = PIDX->target - Value;         // 计算当前误差
    float derror = error - PIDX->last_error;    // 计算误差变化率
    int out1 = error * PIDX->KP -  imu660ra_gyro_z * PIDX->KD + PIDX->KPP * error * fabs(error);
    return clip(out1 , -PIDX->limit, PIDX->limit);
}

void PID_dtarget(PID *pid,float MAX_target,float target,float now_value,uint16 step)
{
    if((target - now_value) > MAX_target && (target - pid->target) > MAX_target)
    {
        pid->target += target / step;
    }
    else
    {
        pid->target = target;
    }
    
}

void PID_Diff_speed(float speed,int diff_speed,PID *left_speed,PID *right_speed)
{
    left_speed->target = speed - diff_speed;
    right_speed->target = speed + diff_speed;
}

void PID_copy(PID *PIDX,PID *PIDY)
{
    PIDX->KP = PIDY->KP;
    PIDX->KI = PIDY->KI;
    PIDX->KD = PIDY->KD;
    PIDX->limit = PIDY->limit;
}





