#include "PTS_Deal.h"
#include "Zebra.h"
#include "clip.h"
#include "image_processing.h"

BoundaryData left_boundary = {0};
BoundaryData right_boundary = {0};
FBoundaryData Fleft_boundary = {0};
FBoundaryData Fright_boundary = {0};
MidlineData midline = {0};

void LeftPts_Deal_Original(void)
{
    left_boundary.original_step = findline_lefthand_adaptive(5,3,left_boundary.original_pts);
}

void LeftPts_Deal_Now(void)
{
    left_boundary.now_step = PtsPerspective(left_boundary.original_pts,left_boundary.now_pts,left_boundary.original_step,MT9V03X_H);
    left_boundary.now_step_original = left_boundary.now_step;
    left_boundary.now_step = blur_points(left_boundary.now_step,3,left_boundary.now_pts);
    left_boundary.now_step = resample_points(left_boundary.now_pts,left_boundary.now_step,Step_Max,resam_point);
}

void RightPts_Deal_Original(void)
{
    right_boundary.original_step = findline_righthand_adaptive(5,3,right_boundary.original_pts);
}

void RightPts_Deal_Now(void)
{
    right_boundary.now_step = PtsPerspective(right_boundary.original_pts,right_boundary.now_pts,right_boundary.original_step,MT9V03X_H);
    right_boundary.now_step_original = right_boundary.now_step;
    right_boundary.now_step = blur_points(right_boundary.now_step,3,right_boundary.now_pts);
    right_boundary.now_step = resample_points(right_boundary.now_pts,right_boundary.now_step,Step_Max,resam_point);
}

void FLeftPts_Deal_Original(void)
{
    Fleft_boundary.original_step = findline_lefthand_adaptive(5,3,Fleft_boundary.original_pts);
}


void FRightPts_Deal_Original(void)
{
    Fright_boundary.original_step = findline_righthand_adaptive(5,3,Fright_boundary.original_pts);
}

bool track_type;

void MidPts_Deal(void)
{
    if (left_boundary.now_step < right_boundary.now_step / 2 && left_boundary.now_step < 20) {
        track_type = 0;
    } else if (right_boundary.now_step < left_boundary.now_step / 2 && right_boundary.now_step < 20) {
        track_type = 1;
    } else if (left_boundary.now_step < 10 && right_boundary.now_step > left_boundary.now_step) {
        track_type = 0;
    } else if (right_boundary.now_step < 10 && left_boundary.now_step > right_boundary.now_step) {
        track_type = 1;
    } else {
        track_type = (left_boundary.now_step >= right_boundary.now_step) ? 0 : 1;
    }

    if(track_type)
    {
        midline.step = track_leftline(left_boundary.now_pts, left_boundary.now_step, midline.pts, 10, 20);
    }
    else
    {
        midline.step = track_rightline(right_boundary.now_pts, right_boundary.now_step, midline.pts, 10, 20);
    }
    midline.step = blur_points(midline.step,3,midline.pts);
    if(midline.pts[0][1] < 120)
    {
        uint8 point[2] = {0};
        if(left_boundary.now_step > 0 && right_boundary.now_step > 0)
        {
            point[0] = (left_boundary.now_pts[0][0] + right_boundary.now_pts[0][0]) / 2;
        }
        else if(left_boundary.now_step > 0)
        {
            point[0] = left_boundary.now_pts[0][0] + WIDTH / 2;
        }
        else if(right_boundary.now_step > 0)
        {
            point[0] = right_boundary.now_pts[0][0] - WIDTH / 2;
        }
        point[1] = 120;
        addline(point,midline.pts[0],midline.pts,0,resam_point);
    }
    midline.step = resample_points(midline.pts, midline.step, Step_Max,resam_point);
    uint8 point[2] = {0};
    if (midline.step > 0 && abs((int)midline.pts[midline.step - 1][0] - (int)midline.pts[0][0]) > 1)
    {
        bool use_fallback = true;
        if (midline.step >= 10)
        {
            int x0 = midline.pts[midline.step - 1][0];
            int y0 = midline.pts[midline.step - 1][1];
            float dx = (float)x0 - (float)midline.pts[midline.step - 10][0];
            float dy = (float)y0 - (float)midline.pts[midline.step - 10][1];

            float t_min = -1.0f;
            if (fabs(dx) > 0.001f) {
                if (dx > 0) {
                    float t = (MT9V03X_W - 1.0f - x0) / dx;
                    if (t >= 0 && (t_min < 0 || t < t_min)) t_min = t;
                } else {
                    float t = -x0 / dx;
                    if (t >= 0 && (t_min < 0 || t < t_min)) t_min = t;
                }
            }
            if (fabs(dy) > 0.001f) {
                if (dy < 0) {
                    float t = -y0 / dy;
                    if (t >= 0 && (t_min < 0 || t < t_min)) t_min = t;
                } else {
                    float t = (MT9V03X_H - 1.0f - y0) / dy;
                    if (t >= 0 && (t_min < 0 || t < t_min)) t_min = t;
                }
            }

            if (t_min > 0) {
                use_fallback = false;
                int extend_x = (int)(x0 + t_min * dx);
                int extend_y = (int)(y0 + t_min * dy);
                point[0] = (uint8)fmin(MT9V03X_W - 1, fmax(0, extend_x));
                point[1] = (uint8)fmin(MT9V03X_H - 1, fmax(0, extend_y));
            }
        }

        if (use_fallback)
        {
            if (midline.pts[midline.step - 1][0] - midline.pts[0][0] > 1) {
                point[0] = MT9V03X_W - 1;
                point[1] = 0;
            } else {
                point[0] = 0;
                point[1] = 0;
            }
        }
        midline.step += addline(midline.pts[midline.step - 1], point, midline.pts, midline.step, resam_point);
    }
    uint8 start_dist = 0;
    if(midline.pts[0][1] < 120)
    {
        for(uint8 i = 0; i < midline.step; i++) {
            if(midline.pts[i][1] < 120) {
                start_dist = i;
                break;
            }
        }
    }
    
    float dist = 0;
    for (uint8 i = 0; i < midline.step; i++) {
        if(i >= start_dist) {
                float dy = fabs((float)(120 - midline.pts[i][1]));
                float dx = fabs((float)(midline.pts[i][0] - 94));
                midline.dist[i] = (dy + dx);
        }
        else {
            midline.dist[i] = 0;
        }
    }
}

float MID_Error;
float KMID_Error;
bool long_state = 0;
bool zebra_state = 0;
bool element_state = 0;
bool element_start = 0;
uint8 long_count = 0;
volatile bool is_compress = false;
float decision = 0;
uint8 high = 0;
uint8 element_count = 0;
void WITE(void);
void Pts_Deal(void)
{
    if(mt9v03x_finish_flag)
    {
        Fleft_boundary.original_step = 0;
        Fright_boundary.original_step = 0;
        left_boundary.original_step = 0;
        right_boundary.original_step = 0;
        Image_Copy(); 
        mt9v03x_finish_flag = 0;
        low_threshold = Region_Otsu(0, mid_position, Mini_high, Start_high);
        Seek_Pts_Seed(Start_high,Mini_high);
        if(zebra_judge(10,0) && (element_count == 0 || element_count == Element_get_count() - 1) && ring_ctrl.kind == no_ring && cross_ctrl.kind == no_cross){
            element_start = 1;
            mid_position = 94;
            Seek_Pts_Seed(Mini_high - 20,Mini_high  - 20);
        }
        LeftPts_Deal_Original();
        LeftPts_Deal_Now();
        RightPts_Deal_Original();
        RightPts_Deal_Now();
        find_corner(&left_boundary, &right_boundary);
        bool stop = stop_check(150);
        if(stop)zebra = 1;
        if(Element_get_count() > 0)
        {
            uint8 element_type = Element_get_type_at(element_count);
            if(element_start){
                switch(element_type)
                {
                    case 0:
                        zebra_judge(10,1);
                        break;
                    case ELEMENT_RING:
                        Ring_Process();
                        break;
                    case ELEMENT_CROSS:
                        cross_process();
                        break;
                    default:
                        // 处理未知元素类型
                        break;
                }
            }
            
            if(ring_ctrl.kind + cross_ctrl.kind != 0)
                element_state = 1;
            
            if(ring_ctrl.kind + cross_ctrl.kind == 0 && element_state)
            {
                if(forward_direction)
                {
                    if(element_count == 0 || element_count == Element_get_count() + 1)
                        element_count = Element_get_count() + 1;
                    else
                        element_count--;
                }
                else
                {
                    element_count++;
                }
                element_state = 0;
            }
        }
        else
        {
            if(ring_ctrl.kind == no_ring && cross_ctrl.kind == no_cross && zebra_state)
                zebra_judge(10,1);
            if(ring_ctrl.kind != no_ring || cross_ctrl.kind != no_cross)
                zebra_state = 1;
            if(cross_ctrl.kind == no_cross)
                Ring_Process();
            if(ring_ctrl.kind == no_ring)
                cross_process();
        }
        MidPts_Deal();
        if(long_count > 3)long_state = 1;
        else{long_state = 0;}
        MID_Error = Get_error_pure_pursuit(&midline, mid_speed, decision);
        high = calculate_minihigh();
        if(high < 45 && ring_ctrl.kind == no_ring && fabs(MID_Error) < 10){
            if(long_count < 6)long_count++;
        }
        else{
            if(long_count > 0)long_count--;
        }
        if(long_count > 3)long_state = 1;
        else long_state = 0;
        if(Send_state)
        {
            while(is_compress);
            image_compress(Image);
            image_compress_boundary(&left_boundary,left_boundary_type);
            image_compress_boundary(&right_boundary,right_boundary_type);
            image_compress_fboundary(&Fleft_boundary,Fleft_boundary_type);
            image_compress_fboundary(&Fright_boundary,Fright_boundary_type);
            image_compress_midline(&midline,midline_type);
            image_compress_cross();
            image_compress_ring();
            parameter_compress_float(MID_Error,error_type);
            parameter_compress_uint8(high,speed_type);
            parameter_compress_float(gyroz_pid.target,gryo_target_type);
            parameter_compress_float(Zangle_acc,gryo_z_type);
            is_compress = true;
        }
       // WITE();
    }   
}

void WITE(void)
{
    ips200_show_gray_image(0,0,Image[0],MT9V03X_W, MT9V03X_H, MT9V03X_W, MT9V03X_H, 0);
    ips200_draw_line(0,Mini_high,MT9V03X_W,Mini_high,RGB565_RED);
    ips200_draw_line(0,Start_high,MT9V03X_W,Start_high,RGB565_RED);
    uint8 point[2] = {0};
    memset(Image[0],0,MT9V03X_W * MT9V03X_H);
     ips200_show_uint(188,20,left_boundary.original_step,3);
     ips200_show_uint(188,40,right_boundary.original_step,3);
    Pts_Show1(left_boundary.original_pts, left_boundary.original_step);
    Pts_Show1(right_boundary.original_pts, right_boundary.original_step);
    // 显示处理
    Pts_Show(Image, left_boundary.now_pts, left_boundary.now_step);
    Pts_Show(Image, right_boundary.now_pts, right_boundary.now_step);
    Pts_Show(Image, midline.pts,midline.step);
    point_show1(original_left);
    point_show1(original_right);

    Pts_Show1(Fleft_boundary.original_pts, Fleft_boundary.original_step);
    Pts_Show1(Fright_boundary.original_pts, Fright_boundary.original_step);

     ips200_show_uint(188,0,midline.step,3);
     ips200_show_uint(188,60,left_boundary.is_straight,3);
     ips200_show_uint(188,80,right_boundary.is_straight,3);
     ips200_show_uint(188,100,left_boundary.Lp_state,3);
     ips200_show_uint(188,120,right_boundary.Lp_state,3);
     ips200_show_uint(188,140,ring_ctrl.kind,3);
     ips200_show_uint(188,160,ring_ctrl.state ,3);
     ips200_show_uint(188,180,original_left[0],3);
     ips200_show_uint(188,200,original_right[0],3);
     ips200_show_uint(188,220,cross_ctrl.state,3);
     ips200_show_uint(188,240,cross_ctrl.kind,3);
     ips200_show_uint(188,260,high,3);
     ips200_show_uint(188,280,mid_position,3);
     ips200_show_uint(188,300,Seed_State,3);
     ips200_show_float(0,300,MID_Error,3,3);
     
     ips200_show_gray_image(0,130,Image[0],MT9V03X_W, MT9V03X_H, MT9V03X_W, MT9V03X_H, 0);
}

void Pts_Test(void)
{
    if(mt9v03x_finish_flag)
    {
        Pts_Deal();
        WITE();
    }
}



