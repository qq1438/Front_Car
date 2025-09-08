#ifndef _image_processing_h_
#define _image_processing_h_

//==================================================================================
// 类型定义和包含文件
//==================================================================================
#include "PTS_Deal.h" // 包含 PTS_Deal.h
#include "zf_common_headfile.h" // 包含通用头文件

typedef enum
{
    no_pts ,    // 无效点状态
    left_pts,   // 左边界点状态
    Right_pts,  // 右边界点状态
    two_pts,    // 双边界点状态
}Pts_state;


//==================================================================================
// 外部变量声明
//==================================================================================
extern uint8 Image[MT9V03X_H][MT9V03X_W]; // 原始图像数组
extern uint8 Seed_State;                 // 种子点状态
extern uint8 original_left[2];           // 原始左边界点
extern uint8 original_right[2];          // 原始右边界点
extern uint8 mid_position;               // 中心位置
extern uint8 Index;                      // 索引变量
extern uint8 width_base;                 // 基础宽度
extern uint32 left_threshold;            // 左边界阈值
extern uint32 right_threshold;           // 右边界阈值
extern uint8 low_threshold;              // 底部阈值

//==================================================================================
// 图像处理基础函数
//==================================================================================
/**
 * @brief 复制图像数据
 */
void Image_Copy(void);


//==================================================================================
// 逆透视变换相关函数 (Image Coordinate -> Bird's-Eye View)
//==================================================================================
/**
 * @brief 初始化图像逆透视变换矩阵
 * @param change_un_Mat 3x3 逆透视变换矩阵
 */
void ImagePerspective_Init(float change_un_Mat[3][3]);

/**
 * @brief 对单个点进行逆透视变换
 * @param y 输入点的 Y 坐标
 * @param x 输入点的 X 坐标
 * @param output 输出变换后的坐标 [x, y]
 */
void CalculateTransform_inverse(uint8 y, uint8 x, uint8 output[2]);

/**
 * @brief 对单个点进行透视变换 (使用预计算矩阵原地修改)
 * @param pts_in 输入俯视图坐标 [x, y]，变换后为原图坐标 [x, y] （这是传入传出）
 */
void ImagePerspective(uint8 pts_in[2]);

/**
 * @brief 对点集进行透视变换
 * @param pts_in 输入点集俯视图坐标
 * @param pts_out 输出变换后的点集原图坐标
 * @param step 输入点集的有效数量
 * @param step_Max pts_in 和 pts_out 数组的最大容量
 * @return uint8 变换后的有效数量
 */
uint8 PtsPerspective(uint8 pts_in[][2], uint8 pts_out[][2], uint8 step, uint8 step_Max);

/**
 * @brief 对单点进行透视变换 (通过调用 CalculateTransform)
 * @param pt_in 输入俯视图坐标点 [x, y]
 * @param pt_out 输出变换后的点原图坐标 [x, y]
 * @return uint8 CalculateTransform 的返回值 (状态标志位)
 */
uint8 TransformSinglePoint(uint8 pt_in[2], uint8 pt_out[2]);

/**
 * @brief 坐标变换 (逆透视变换的核心实现)
 * @param y 输入点的 Y 坐标
 * @param x 输入点的 X 坐标
 * @param output 输出变换后的坐标 [x, y]
 * @return uint8 状态标志位
 */
uint8 CalculateTransform(uint8 y, uint8 x, uint8 output[2]);


//==================================================================================
// 图像阈值处理
//==================================================================================
/**
 * @brief 对图像指定区域进行大津 (Otsu) 阈值处理
 * @param x_start 区域起始 X 坐标
 * @param x_end 区域结束 X 坐标
 * @param y_start 区域起始 Y 坐标
 * @param y_end 区域结束 Y 坐标
 * @return uint8 计算得到的阈值
 */
uint8 Region_Otsu(uint8 x_start, uint8 x_end, uint8 y_start, uint8 y_end);

/**
 * @brief 计算指定列的大津 (Otsu) 阈值
 * @param column_x 需要计算阈值的图像列坐标
 * @return uint8 计算得到的阈值
 */
uint8 otsu_threshold(uint8 column_x);

/**
 * @brief 计算自适应阈值
 * @param y 像素点 Y 坐标
 * @param x 像素点 X 坐标
 * @param block 局部邻域阈值计算的窗口大小 (边长)
 * @param clip_value 阈值计算的裁剪值
 * @return uint8 计算得到的自适应阈值
 */
uint8 adaptiveThreshold(uint8 y, uint8 x, uint8 block, int8 clip_value);

/**
 * @brief 对图像进行高斯模糊滤波
 * @param x 像素点 X 坐标
 * @param y 像素点 Y 坐标
 */
void blur(uint8 x,uint8 y);


//==================================================================================
// 种子点和边界检测
//==================================================================================
/**
 * @brief 在指定高度范围内寻找种子点
 * @param High 搜索区域的最高 Y 坐标
 * @param mini_high 搜索区域的最低 Y 坐标
 */
void Seek_Pts_Seed(uint8 High, uint8 mini_high);

/**
 * @brief 从种子点向上搜索边界
 * @param point 种子点坐标 (point[0] = y, point[1] = x)
 * @param seed_kind 种子点类型 (如，左边界、右边界)
 */
void seek_up(uint8 point[2], uint8 seed_kind);

/**
 * @brief 从种子点向上搜索边界
 * @param x 需要搜索的列的X坐标
 * @return uint8 找到的点的y坐标
 */
uint8 Seek_TOP(uint8 x);

/**
 * @brief 使用自适应阈值搜索左边界线点集
 * @param block_size 自适应阈值计算的窗口大小
 * @param clip_value 自适应阈值计算的裁剪值
 * @param pts_arry 用于存储找到的左边界点数组
 * @return uint8 找到的点数量
 */
uint8 findline_lefthand_adaptive(uint8 block_size, uint8 clip_value, uint8 pts_arry[][2]);

/**
 * @brief 使用自适应阈值搜索右边界线点集
 * @param block_size 自适应阈值计算的窗口大小
 * @param clip_value 自适应阈值计算的裁剪值
 * @param pts_arry 用于存储找到的右边界点数组
 * @return uint8 找到的点数量
 */
uint8 findline_righthand_adaptive(uint8 block_size, uint8 clip_value, uint8 pts_arry[][2]);


//==================================================================================
// 边界线跟踪
//==================================================================================
/**
 * @brief 跟踪左边界线
 * @param pts_in 输入左边界候选点集
 * @param num 输入点集的有效数量
 * @param pts_out 输出跟踪到的左边界线点集
 * @param approx_num 近似计算时使用的点数
 * @param dist 跟踪匹配的距离阈值
 * @return uint8 跟踪到的左边界线上的点数
 */
uint8 track_leftline(uint8 pts_in[][2], uint8 num, uint8 pts_out[][2], int8 approx_num, uint8 dist);

/**
 * @brief 跟踪右边界线
 * @param pts_in 输入右边界候选点集
 * @param num 输入点集的有效数量
 * @param pts_out 输出跟踪到的右边界线点集
 * @param approx_num 近似计算时使用的点数
 * @param dist 跟踪匹配的距离阈值
 * @return uint8 跟踪到的右边界线上的点数
 */
uint8 track_rightline(uint8 pts_in[][2], uint8 num, uint8 pts_out[][2], int8 approx_num, uint8 dist);

/**
 * @brief 跟踪左边界线上的特定点
 * @param pts_in 输入左边界线点集
 * @param num 输入点集的有效数量
 * @param ID 要跟踪的点的索引标识
 * @param pts_out 输出跟踪到的点坐标
 * @param approx_num 近似计算时使用的点数
 * @param dist 跟踪匹配的距离阈值
 */
void track_leftpoint(uint8 pts_in[][2], uint8 num, uint8 ID, uint8 pts_out[2], int8 approx_num, uint8 dist);

/**
 * @brief 跟踪右边界线上的特定点
 * @param pts_in 输入右边界线点集
 * @param num 输入点集的有效数量
 * @param ID 要跟踪的点的索引标识
 * @param pts_out 输出跟踪到的点坐标
 * @param approx_num 近似计算时使用的点数
 * @param dist 跟踪匹配的距离阈值
 */
void track_rightpoint(uint8 pts_in[][2], uint8 num, uint8 ID, uint8 pts_out[2], int8 approx_num, uint8 dist);


//==================================================================================
// 点集处理和滤波
//==================================================================================
/**
 * @brief 对点集进行模糊滤波 (均值滤波)
 * @param step 输入点集的有效数量
 * @param kernel 模糊核的大小
 * @param pts_in 输入点集数组 (原地修改)
 * @return uint8 滤波后的有效数量 (可能不变)
 */
uint8 blur_points(uint8 step, uint8 kernel, uint8 pts_in[][2]);

/**
 * @brief 对点集进行重采样，使用固定间距
 * @param pts_in 输入点集数组
 * @param step1 输入点集的有效数量
 * @param step2 输入点集数组的最大容量
 * @param dist 重采样的点间距
 * @return uint8 重采样后的有效数量
 */
uint8 resample_points(uint8 pts_in[][2], uint8 step1, uint8 step2, uint8 dist);

/**
 * @brief 在两点之间添加直线上的点 (线性插值)
 * @param location1 直线起始坐标
 * @param location2 直线终点坐标
 * @param pts 用于存储添加点的数组
 * @param add_location 开始添加点的数组索引
 * @param dist 添加点之间的距离
 * @return uint8 添加点数量，新的有效数量为 (add_location + 添加的点数)
 */
uint8 addline(uint8 location1[2], uint8 location2[2], uint8 pts[][2], uint8 add_location, uint8 dist);

/**
 * @brief 根据三点定义的二次贝塞尔曲线添加点 (插值)
 * @param location1 贝塞尔曲线起始点
 * @param location2 贝塞尔曲线控制点
 * @param location3 贝塞尔曲线终点
 * @param pts 用于存储添加点的数组
 * @param add_location 开始添加点的数组索引
 * @param dist 添加点之间的近似距离 (参考值)
 * @return uint8 添加点数量，新的有效数量为 (add_location + 添加的点数)
 */
uint8 add_three_point_bezier(uint8 location1[2], uint8 location2[2], uint8 location3[2], uint8 pts[][2], uint8 add_location, uint8 dist);


//==================================================================================
// 几何计算和特征提取
//==================================================================================
/**
 * @brief 计算点集在指定点处的局部角度
 * @param pts_in 输入的点集数组
 * @param num 输入点集的有效数量
 * @param ID 计算角度的目标点索引
 * @param dist 计算角度时考虑的邻近点距离
 * @return float 计算得到的局部角度 (弧度或度，需要实际确认)
 */
float local_angle_points(uint8 pts_in[][2], uint8 num, uint8 ID, uint8 dist);

/**
 * @brief 使用三点计算曲率 (基于 Menger 曲率)
 * @param P0 第一个输入点
 * @param P1 第二个输入点 (中心点)
 * @param P2 第三个输入点
 * @return float 计算得到的曲率
 */
float compute_curvature(uint8 P0[2], uint8 P1[2], uint8 P2[2]);

/**
 * @brief 获取点集中的最高 Y 坐标 (通过遍历图像中的最高和最低点确定)
 * @param pts_in 输入的点集数组
 * @param num 输入点集的有效数量
 * @return uint8 点集中的最高 Y 坐标
 */
uint8 Get_high(uint8 pts_in[][2], uint8 num);

/**
 * @brief 计算两点之间欧几里得距离
 * @param pt1 第一个输入点
 * @param pt2 第二个输入点
 * @return float 两点的距离
 */
float Get_Distance(uint8 pt1[2], uint8 pt2[2]);

/**
 * @brief 对角度数组进行非极大值抑制 (NMS)
 * @param angle_in 输入的角度数组
 * @param num 输入数组元素个数
 * @param angle_out 输出经过 NMS 处理的角度数组
 * @param kernel NMS 处理的窗口大小
 */
void nms_angle(float angle_in[], int num, float angle_out[], int kernel);


//==================================================================================
// 误差计算 (需要与控制模块配合)
//==================================================================================
/**
 * @brief 根据中线数据和速度计算控制误差
 * @param midline 中线数据结构指针
 * @param speed 当前速度
 * @param speed_decision 速度相关的决策参数
 * @return float 计算得到的控制误差值
 */
float Get_error(MidlineData *midline, int speed, float speed_decision);

/**
 * @brief 使用 Pure Pursuit 算法计算控制误差
 * @param midline 中线数据结构指针
 * @param speed 当前速度
 * @param speed_decision 速度相关的决策参数
 * @return float 计算得到的控制误差值
 */
float Get_error_pure_pursuit(MidlineData *midline, int speed, float speed_decision);

/**
 * @brief 使用 Canny 边缘检测算法在指定行中查找边缘
 * @param row 要查找的行
 * @param start_x 开始搜索的列
 * @param direction 搜索方向 (0: 左, 1: 右)
 * @return uint8 找到的边缘数量
 */
uint8 find_edge_canny_row(uint8 row, uint8 start_x, uint8 direction);

/**
 * @brief 使用 Canny 边缘检测算法在指定列中查找边缘
 * @param col 要查找的列
 * @param start_y 开始搜索的行
 * @param direction 搜索方向 (0: 向下, 1: 向上)
 * @return uint8 找到的边缘的行坐标
 */
uint8 find_edge_canny_col(uint8 col, uint8 start_y, uint8 direction);


#endif // _image_processing_h_

    