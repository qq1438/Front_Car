#include "speed_decision.h"


uint8 calculate_minihigh(void)
{
    uint8 minihigh = 120;
    for(int8 i = -6; i <= 6; i++)
    {
        if(mid_position + i < 0 || mid_position + i > 188)
        {
            continue;
        }
        uint8 high = find_edge_canny_col(mid_position + i,115,1);
        if(high < minihigh)
        {
            minihigh = high;
        }
    }
    return minihigh;
}

float calculate_curvature(BoundaryData *left, BoundaryData *right)
{
    const uint8_t min_points = 10;
    float left_curv = 0;
    float right_curv = 0;
    if(left->now_step > 10){
        uint8_t P1_left[2] = { left->now_pts[1][0], left->now_pts[1][1] };
        uint8_t P2_left[2] = { left->now_pts[left->now_step / 2][0], left->now_pts[left->now_step / 2][1] };
        uint8_t P3_left[2] = { left->now_pts[left->now_step - 1][0], left->now_pts[left->now_step - 1][1] };
        left_curv = compute_curvature(P1_left, P2_left, P3_left);
    }else{
        left_curv = 1;
    }
    if(right->now_step > 10){
        uint8_t P1_right[2] = { right->now_pts[1][0], right->now_pts[1][1] };
        uint8_t P2_right[2] = { right->now_pts[right->now_step / 2][0], right->now_pts[right->now_step / 2][1] };
        uint8_t P3_right[2] = { right->now_pts[right->now_step - 1][0], right->now_pts[right->now_step - 1][1] };
        right_curv = compute_curvature(P1_right, P2_right, P3_right);
    }else{
        right_curv = 1;
    }
    return (left_curv + right_curv) * 1000 / 2.0f;
}
