#include "menu.h"
#include "zf_common_headfile.h"
#include "parameter_flash.h"
#include "PTS_Deal.h"

// 绘制进度条函数
void draw_progress_bar(uint16 x, uint16 y, uint16 width, uint16 height, uint8 progress)
{
    static uint8  init_flag        = 0;          // 是否已经绘制边框
    static uint16 prev_x          = 0;
    static uint16 prev_y          = 0;
    static uint16 prev_width      = 0;
    static uint16 prev_height     = 0;
    static uint16 prev_filled_w   = 0;          // 上一次填充宽度
    static uint16 current_color   = RGB565_RED; // 当前进度条颜色

    uint16 i;
    uint16 filled_width;
    uint16 new_color;

    // -------------------- 参数安全检查 --------------------
    if (x + width >= ips200_width_max)
        width = ips200_width_max - x - 5;  // 留出5像素安全边距

    if (y + height >= ips200_height_max)
        height = ips200_height_max - y - 5;  // 留出5像素安全边距

    if (progress > 100)
        progress = 100;

    // -------------------- 计算当前填充宽度 --------------------
    filled_width = (uint16)((width * progress) / 100);
    if (filled_width > width - 2)
        filled_width = width - 2;

    // -------------------- 首次或位置尺寸变化时重绘边框 --------------------
    if (!init_flag || prev_x != x || prev_y != y || prev_width != width || prev_height != height)
    {
        // 更新记录
        init_flag   = 1;
        prev_x      = x;
        prev_y      = y;
        prev_width  = width;
        prev_height = height;

        // 重设上一次进度
        prev_filled_w = 0;
        current_color = RGB565_RED;

        // 绘制外框（白色矩形）
        ips200_draw_line(x, y, x + width, y, RGB565_WHITE);
        ips200_draw_line(x, y + height, x + width, y + height, RGB565_WHITE);
        ips200_draw_line(x, y, x, y + height, RGB565_WHITE);
        ips200_draw_line(x + width, y, x + width, y + height, RGB565_WHITE);
    }

    // -------------------- 根据进度决定新颜色 --------------------
    if (progress < 30)
        new_color = RGB565_RED;
    else if (progress < 70)
        new_color = RGB565_YELLOW;
    else
        new_color = RGB565_GREEN;

    // -------------------- 刷新逻辑 --------------------
    // 1. 如果颜色区间变化，则重绘整个填充区
    if (new_color != current_color)
    {
        current_color = new_color;
        uint16 start_x = x + 1;
        uint16 end_x   = x + filled_width;
        for (i = 1; i < height && i < 19; i++)
        {
            if (start_x < ips200_width_max && end_x < ips200_width_max && start_x <= end_x)
                ips200_draw_line(start_x, y + i, end_x, y + i, current_color);
        }
    }
    // 2. 否则，如果仅进度变化，则只更新差异部分
    else if (filled_width != prev_filled_w)
    {
        if (filled_width > prev_filled_w)
        {
            // 进度增加 -> 填充新增区域
            uint16 start_x = x + 1 + prev_filled_w;
            uint16 end_x   = x + filled_width;
            for (i = 1; i < height && i < 19; i++)
            {
                if (start_x < ips200_width_max && end_x < ips200_width_max && start_x <= end_x)
                    ips200_draw_line(start_x, y + i, end_x, y + i, current_color);
            }
        }
        else // 进度减小
        {
            // 清除多余部分
            uint16 start_x = x + 1 + filled_width;
            uint16 end_x   = x + prev_filled_w;
            for (i = 1; i < height && i < 19; i++)
            {
                if (start_x < ips200_width_max && end_x < ips200_width_max && start_x <= end_x)
                    ips200_draw_line(start_x, y + i, end_x, y + i, RGB565_BLACK);
            }
        }
    }

    // 更新记录，为下一次调用做准备
    prev_filled_w = filled_width;

    // -------------------- 更新进度文本 --------------------
    if (x + width + 30 < ips200_width_max && y + height/2 < ips200_height_max)
    {
        // 先清除原来的数字区域（最多三位数字）
        ips200_draw_line(x + width + 5, y + height/2 - 1, x + width + 5 + 24, y + height/2 - 1, RGB565_BLACK);
        ips200_draw_line(x + width + 5, y + height/2 + 8, x + width + 5 + 24, y + height/2 + 8, RGB565_BLACK);
        // 重新显示
        ips200_show_string(x + width + 10, y + height/2 - 8, "%");
        ips200_show_uint(x + width + 5, y + height/2 - 8, progress, 3);
    }
}

// 主菜单和子菜单
Menu mainMenu;

// 选择存储状态的辅助函数
static uint8 select_storage_state(void)
{
    uint8 selection = Send_state ? 1 : 0;  // 默认为当前的Send_state值
    
    // 显示选择界面
    ips200_clear();
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(20, 20, "OPEN STORAGE?");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    ips200_show_string(40, 60, "0. CLOSE");
    ips200_show_string(40, 80, "1. OPEN");
    
    // 显示当前选择
    ips200_set_color(RGB565_BLUE, RGB565_BLACK);
    ips200_show_string(20, selection ? 80 : 60, ">");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    key_flag = 0;
    
    // 等待用户选择
    while (1)
    {
        if (key_flag != 0)
        {
            switch (key_flag)
            {
                case Button_1:  // 上
                case Button_2:  // 下
                    // 清除上一个选择标记
                    ips200_set_color(RGB565_BLACK, RGB565_BLACK);
                    ips200_show_string(20, selection ? 80 : 60, ">");
                    
                    // 切换选择
                    selection = selection ? 0 : 1;
                    
                    // 显示新的选择标记
                    ips200_set_color(RGB565_BLUE, RGB565_BLACK);
                    ips200_show_string(20, selection ? 80 : 60, ">");
                    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
                    break;
                    
                case Button_3:  // 确认
                    Send_state = selection;
                    ips200_set_color(RGB565_GREEN, RGB565_BLACK);
                    ips200_show_string(40, 110, "Setting Saved!");
                    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
                    system_delay_ms(500);
                    return 1;  // 确认选择
                    
                case Button_4:  // 取消
                    return 0;  // 取消操作
            }
            key_flag = 0;
        }
    }
}

// 选择方向的辅助函数
static uint8 select_direction_state(void)
{
    uint8 dir_selection = forward_direction ? 1 : 0;
    
    // 显示方向选择界面
    ips200_clear();
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(20, 20, "Direction?");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    ips200_show_string(40, 60, "0. Forward");
    ips200_show_string(40, 80, "1. Reverse");
    
    ips200_set_color(RGB565_BLUE, RGB565_BLACK);
    ips200_show_string(20, dir_selection ? 80 : 60, ">");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    key_flag = 0;
    
    while (1)
    {
        if (key_flag != 0)
        {
            switch (key_flag)
            {
                case Button_1:
                case Button_2:
                    ips200_set_color(RGB565_BLACK, RGB565_BLACK);
                    ips200_show_string(20, dir_selection ? 80 : 60, ">");
                    dir_selection = dir_selection ? 0 : 1;
                    ips200_set_color(RGB565_BLUE, RGB565_BLACK);
                    ips200_show_string(20, dir_selection ? 80 : 60, ">");
                    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
                    break;
                    
                case Button_3:
                    forward_direction = dir_selection;
                    ips200_set_color(RGB565_GREEN, RGB565_BLACK);
                    if (forward_direction)
                        ips200_show_string(40, 110, "Reverse Mode!");
                    else
                        ips200_show_string(40, 110, "Forward Mode!");
                    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
                    system_delay_ms(500);
                    return 1;  // 确认选择
                    
                case Button_4:
                    return 0;  // 取消操作
            }
            key_flag = 0;
        }
    }
}

// 显示退出动画的辅助函数
static void show_exit_animation(void)
{
    uint8 progress = 0;
    char status_text[20];
    uint8 i;
    
    // 获取屏幕尺寸并设置进度条参数
    uint16 screen_width = ips200_width_max;
    uint16 screen_height = ips200_height_max;
    uint16 bar_x = 20;
    uint16 bar_y = screen_height / 2;
    uint16 bar_width = screen_width - 80;
    uint16 bar_height = 20;
    
    // 确保参数在安全范围内
    if (bar_width > screen_width - 40)
        bar_width = screen_width - 40;
    if (bar_y + 50 > screen_height)
        bar_y = screen_height - 80;
    
    // 初始化存储（如果启用）
    if(Send_state)
    {
        image_storage_init();
        erase_storage_block();
    }
    
    // 显示退出信息
    ips200_clear();
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(20, 20, "Exiting menu system...");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    ips200_show_string(20, bar_y - 20, "Progress:");
    
    // 进度条动画
    while (progress <= 100)
    {
        // 根据进度显示不同状态文本
        if (progress < 30)
            strcpy(status_text, "Saving settings...");
        else if (progress < 60)
            strcpy(status_text, "Cleaning up...");
        else if (progress < 90)
            strcpy(status_text, "Finalizing...");
        else
            strcpy(status_text, "Complete!");
        
        // 更新状态文本（仅在特定进度点）
        if(progress == 30 || progress == 60 || progress == 90 || progress == 0)
        {
            // 清除文本区域
            for (i = 0; i < 20 && bar_y + bar_height + 10 + i < screen_height; i++)
            {
                if (20 + 160 < screen_width)
                    ips200_draw_line(20, bar_y + bar_height + 10 + i, 20 + 160, bar_y + bar_height + 10 + i, RGB565_BLACK);
            }
            
            // 显示当前状态文本
            if (bar_y + bar_height + 10 < screen_height - 20)
                ips200_show_string(20, bar_y + bar_height + 10, status_text);
        }
        
        // 绘制进度条
        draw_progress_bar(bar_x, bar_y, bar_width, bar_height, progress);
        
        progress += 1;
        system_delay_ms(10);
    }
    
    // 显示完成信息
    ips200_set_color(RGB565_GREEN, RGB565_BLACK);
    if (bar_y + bar_height + 40 < screen_height - 10)
        ips200_show_string(20, bar_y + bar_height + 40, "Exit completed!");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    system_delay_ms(1000);
}

// 退出菜单系统的功能函数
void exit_menu_system(void)
{
    gpio_set_level(P11_6,0);
    // 选择存储状态
    if (!select_storage_state())
        return;  // 用户取消操作
    
    // 选择方向
    if (!select_direction_state())
        return;  // 用户取消操作
    
    // 显示退出动画
    show_exit_animation();
    
    // 设置退出标志
    g_menu_exit_flag = 1;
    key_flag = Button_4;  // 模拟按下返回按钮
}

void video_playback(void)
{
    uint8 key = 0;
    image_read_frame_count();
    uint32 frame_count = get_frame_count();
    // Check if there are stored frames
    if (frame_count == 0)
    {
        ips200_set_color(RGB565_RED, RGB565_BLACK);
        ips200_show_string(20, 80, "No stored images!");
        ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        system_delay_ms(1000);
        return;
    }
    
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    
    // Read the first frame and display
    if (read_compressed_image(go) == STORAGE_OK)
    {
        image_data_analysis();
    }
    
    // Playback control loop
    while (1)
    {
        // Check for key press
        if (key_flag != 0)
        {
            key = key_flag;
            key_flag = 0;
            
            switch (key)
            {
                case Button_1:  // Previous frame
                    read_compressed_image(back);
                    break;
                    
                case Button_2:  // Next frame
                    read_compressed_image(go);
                    
                    break;

                case Button_3:  // Next 10 frames
                    read_compressed_image(go_go);
                    break;
                    
                case Button_4:  // Return
                    read_compressed_image(back_back);
                    break;
                    
                default:
                    break;
            }
        }
        image_data_analysis();
        WITE();
    }
}


void Data_playback(void)
{
    send_signel();
    image_read_frame_count();
    uint32 frame_count = get_frame_count();
    // 检查是否有存储的帧
    if (frame_count == 0)
    {
        ips200_set_color(RGB565_RED, RGB565_BLACK);
        ips200_show_string(20, 80, "No stored images!");
        ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        system_delay_ms(1000);
        return;
    }

    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    while (1)
    {
        if(read_compressed_data() == STORAGE_END)break;
        data_analysis();
        send_value();
    }
}


// 初始化测试菜单
void init_test_menu(void)
{
    // 初始化主菜单
    strncpy(mainMenu.title, "Main Menu", MAX_MENU_NAME_LEN-1);
    mainMenu.itemCount = 0;
    mainMenu.currentSelection = 0;
    mainMenu.parentMenu = NULL;
    
    // 创建主菜单项
    menu_create_item(&mainMenu, "Image Show", Pts_Test, NULL);
    menu_create_item(&mainMenu, "perspective", Get_inverse_matrix, NULL);
    menu_create_item(&mainMenu, "Adjust Parameters", parameter_menu_entry,NULL); 
    menu_create_item(&mainMenu, "Scheme Management", scheme_menu_entry, NULL);  // 添加方案管理
    menu_create_item(&mainMenu, "Element Manager", element_menu_entry, NULL);  // 添加元素管理系统
    menu_create_item(&mainMenu, "Exposure Adjust", exposure_time_adjust, NULL);  // 添加相机参数调整选项
    menu_create_item(&mainMenu, "Video Playback", video_playback, NULL);  // 添加回放功能
    menu_create_item(&mainMenu, "Data Playback", Data_playback, NULL);  // 添加回放功能
    menu_create_item(&mainMenu, "Exit Menu", exit_menu_system, NULL);  // 添加退出选项
    
}

// 菜单系统测试函数
void menu_open(void)
{
    // 初始化菜单系统
    menu_init();
    
    // 重置菜单退出标志
    menu_reset_exit_flag();
    
    // 初始化测试菜单
    init_test_menu();
    
    // 设置当前菜单为主菜单
    menu_set_current(&mainMenu);
    
    // 菜单处理循环
    while (1)
    {
        // 处理菜单
        g_currentMenu = menu_process(g_currentMenu);
        if (g_currentMenu == NULL)
        {
            // 菜单系统已退出
            break;
        }   
        
        // 延时
        system_delay_ms(10);
    }
    
    // 菜单系统退出后清屏
    ips200_clear();
}
