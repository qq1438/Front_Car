#ifndef _PIT_Demo_h_
#define _PIT_Demo_h_

#include "zf_common_headfile.h"

extern PID MID_PID;
extern PID gyroz_pid;
extern LADRC Lspeed_ladrc;
extern LADRC Rspeed_ladrc;
extern float speed;
extern float add_speed;
extern float Zangle_acc;
extern float Zangle_gyro;
extern int mid_speed;
extern int left_speed;
extern int right_speed;

float Get_gyro_z(uint8 time);

#endif
