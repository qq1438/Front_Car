#include "PIT_Demo.h"
#include "Zebra.h"

#define speed_over(x) x * 16.8

PID MID_PID;
PID gyroz_pid;
LADRC Lspeed_ladrc;
LADRC Rspeed_ladrc;

float Get_gyro_z(uint8 time)
{
    float sum_gyro_z = 0;
    for(uint8 i = 0; i < time; i++)
    {
        imu660ra_get_gyro();
        float data = imu660ra_gyro_transition(imu660ra_gyro_z);
        sum_gyro_z += data;
    }   
    return sum_gyro_z / (time * 1.0);
}

uint32 stop_distance = 0;
bool is_start = 1;
float speed_target = 0,target_gyroz = 0;
int left_speed = 0,right_speed = 0;
int left_pwm = 0,right_pwm = 0;
int speed_out = 0,mid_speed = 0;
float speed = 0,add_speed = 0;
float Zangle_acc = 0,Zangle_gyro = 0;
uint8 times = 0, FOC_Error = 0;
IFX_INTERRUPT(cc60_pit_ch1_isr, 0, CCU6_0_CH1_ISR_PRIORITY)
{
    interrupt_global_enable(0);
    pit_clear_flag(CCU60_CH1);
    times++;
    speed_target = speed_over(speed);
    if(long_state){
        speed_target += speed_over(add_speed);
    }
    if(zebra==1)
    {
        speed_target = 0;
        if((left_speed + right_speed) / 2 < 50)
        {
            nec_stop_flag = 1;
        }
        pwm_set_duty(ATOM0_CH0_P21_2,0);
        pwm_set_duty(ATOM0_CH1_P21_3,0);
    }
    else{
        pwm_set_duty(ATOM2_CH3_P11_6,10000);
    }
    if(times == 2){
        times = 0;
        gyroz_pid.target = (float)PID_Position(&MID_PID,MID_Error);
        Zangle_acc = Get_gyro_z(1);
        speed_out = (int)PID_Position(&gyroz_pid, Zangle_acc);
        Diff_speed_ladrc(speed_target,speed_out,&Lspeed_ladrc,&Rspeed_ladrc);
    }
    left_speed = encoder_get_count(TIM4_ENCODER);
    right_speed = -encoder_get_count(TIM2_ENCODER);
    mid_speed = speed_target;
    encoder_clear_count(TIM4_ENCODER);
    encoder_clear_count(TIM2_ENCODER);
    if(is_start)
    {
        LADRC_dtarget(speed_target,(left_speed + right_speed) / 2,100,&Lspeed_ladrc,&Rspeed_ladrc);
        if((left_speed + right_speed) / 2 > 20) gpio_set_level(P11_6,1);
        if((left_speed + right_speed) / 2 >= speed_target / 2){
            is_start = 0;

        }
    }
    left_pwm = LADRC_Update(&Lspeed_ladrc,left_speed);
    right_pwm = LADRC_Update(&Rspeed_ladrc,right_speed);
    uint16 adc_value = adc_mean_filter_convert(ADC0_CH11_A11,10);
    float voltage = adc_value * 0.008614748;
    left_pwm *= (12 / voltage);
    right_pwm *= (12 / voltage);
    gpio_set_level(P02_5,left_pwm>0?1:0);
    gpio_set_level(P02_7,right_pwm>0?0:1);

    pwm_set_duty(ATOM0_CH4_P02_4,clip(abs(left_pwm),0,Lspeed_ladrc.limit));
    pwm_set_duty(ATOM0_CH6_P02_6,clip(abs(right_pwm),0,Rspeed_ladrc.limit));

}

bool Last_IR_Flag = 1;
IFX_INTERRUPT(cc60_pit_ch0_isr, 0, CCU6_0_CH0_ISR_PRIORITY)
{
    interrupt_global_enable(0);
    pit_clear_flag(CCU60_CH0);
    key_scanner();
    key_scan();
    
    bool flag = IR_Read();
    if(!flag && !Last_IR_Flag)
    {
        pit_disable(CCU60_CH1);
        pwm_set_duty(ATOM0_CH4_P02_4, 0);
        pwm_set_duty(ATOM0_CH6_P02_6, 0);
        pwm_set_duty(ATOM2_CH3_P11_6, 0);
        nec_stop_flag = true;
    }
    Last_IR_Flag = flag;
}

