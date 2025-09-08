#include "PTS_Deal.h"

bool zebra = false;

bool judge_time(uint8 y,int target);

/**
 * @brief 斑马线检测函数，根据速度和阈值判定是否检测到斑马线
 * @param target 边缘变化次数阈值，当变化次数大于该值时，认为检测到斑马线
 */
bool zebra_judge(int target,bool state)
{
    for(int i = Start_high; i >= Mini_high; i--) {
        if(judge_time(i, target)) {
            if(state)zebra = true;
            return true;
        } 
    }
    return false;
}

/**
 * @brief 判断指定位置是否满足斑马线判定条件
 * @param position 图像垂直位置（对应边界点的索引）
 * @param target 边缘变化次数阈值
 * @return 如果满足条件返回 true，否则返回 false
 */
bool judge_time(uint8 y,int target)
{
    uint8 count = 0;
    bool now_state = false, last_state = false;
    
    // 设置初始状态为第一个像素的状态
    if(Image[y][0] > low_threshold) {
        last_state = true;
    } else {
        last_state = false;
    }
    
    // 从第二个像素开始计算边缘变化次数
    for(uint8 i = 1; i <= 187; i++) {
        if(Image[y][i] > low_threshold) {
            now_state = true;
        } else {
            now_state = false;
        }
        
        // 检测到状态变化时计数加1
        if(now_state != last_state) {
            count++;
        }
        last_state = now_state;
    }
    return (count > target);
}

uint8 stop_check_count = 0;
bool stop_check(uint8 threshold)
{
    int sum = 0;
    for(uint8 i = 0; i < MT9V03X_W; i++)
    {
        if(Image[Start_high][i] < low_threshold)
        {
            sum++;
        }
    }
    if(sum > threshold)stop_check_count++;
    else stop_check_count = 0;
    if(stop_check_count > 3)return true;
    else return false;
}
