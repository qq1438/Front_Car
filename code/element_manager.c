#include "element_manager.h"
#include "zf_driver_flash.h"
#include "zf_device_ips200.h"
#include "key.h"
#include "Ring.h"
#include "cross.h"
#include <string.h>

//===================================================全局变量定义===================================================

bool forward_direction = 0;
// 元素序列存储
ElementSequence g_element_sequence = {0};

//===================================================校验和计算===================================================

static uint32 calculate_checksum(const ElementSequence* seq)
{
    uint32 checksum = 0;
    checksum += seq->count;
    
    for(uint8 i = 0; i < MAX_ELEMENTS; i++)
    {
        checksum += (uint32)seq->sequence[i] * (i + 1);
    }
    
    return checksum;
}

//===================================================Flash存储相关函数===================================================

void Element_flash_save(void)
{
    // 计算校验和
    g_element_sequence.checksum = calculate_checksum(&g_element_sequence);
    
    // 擦除Flash页面
    flash_erase_page(0, ELEMENT_FLASH_PAGE);
    
    // 将数据复制到缓冲区
    memcpy(flash_union_buffer, &g_element_sequence, sizeof(ElementSequence));
    
    // 写入Flash
    flash_write_page_from_buffer(0, ELEMENT_FLASH_PAGE);
}

void Element_flash_load(void)
{
    // 从Flash读取数据到缓冲区
    flash_read_page_to_buffer(0, ELEMENT_FLASH_PAGE);
    
    // 从缓冲区复制数据
    ElementSequence loaded_seq;
    memcpy(&loaded_seq, flash_union_buffer, sizeof(ElementSequence));
    
    // 数据有效性检查
    uint8 data_valid = 1;
    
    // 检查元素数量
    if(loaded_seq.count > MAX_ELEMENTS)
    {
        data_valid = 0;
    }
    
    // 检查校验和
    uint32 expected_checksum = calculate_checksum(&loaded_seq);
    if(loaded_seq.checksum != expected_checksum)
    {
        data_valid = 0;
    }
    
    // 检查元素类型有效性
    for(uint8 i = 0; i < loaded_seq.count && data_valid; i++)
    {
        if(!Element_is_valid_type(loaded_seq.sequence[i]))
        {
            data_valid = 0;
        }
    }
    
    if(data_valid)
    {
        // 数据有效，使用加载的数据
        memcpy(&g_element_sequence, &loaded_seq, sizeof(ElementSequence));
    }
    else
    {
        // 数据无效，重置为默认值
        Element_reset_to_default();
    }
}

void Element_reset_to_default(void)
{
    // 清空序列
    memset(&g_element_sequence, 0, sizeof(ElementSequence));
    
    // 设置默认序列：斑马线 -> 环岛 -> 十字路口
    g_element_sequence.count = 0;
    for(uint8 i = 0; i < MAX_ELEMENTS; i++)
    {
        g_element_sequence.sequence[i] = 0;
    }
    
    // 计算校验和
    g_element_sequence.checksum = calculate_checksum(&g_element_sequence);
}

//===================================================元素序列管理函数===================================================

void Element_set_sequence(uint8 count, ElementType* sequence)
{
    if(count > MAX_ELEMENTS)
    {
        count = MAX_ELEMENTS;
    }
    
    // 清空当前序列
    memset(&g_element_sequence, 0, sizeof(ElementSequence));
    
    // 设置新序列
    g_element_sequence.count = count;
    for(uint8 i = 0; i < count; i++)
    {
        g_element_sequence.sequence[i] = sequence[i];
    }
    
    // 计算校验和
    g_element_sequence.checksum = calculate_checksum(&g_element_sequence);
}

//===================================================元素检测函数===================================================

uint8 Element_get_count(void)
{
    return g_element_sequence.count;
}

ElementType Element_get_type_at(uint8 index)
{
    if(index < g_element_sequence.count)
    {
        return g_element_sequence.sequence[index];
    }
    return 0; 
}

uint8 Element_get_current_index(void)
{
    // 这个函数需要从PTS_Deal.c获取当前索引
    // 为了避免模块耦合，建议在PTS_Deal.c中实现类似功能
    extern uint8 element_count;
    return element_count;
}

//===================================================工具函数===================================================

const char* Element_get_name(ElementType type)
{
    switch(type)
    {
        case ELEMENT_RING:  return "Ring";
        case ELEMENT_CROSS: return "Cross";
        default:            return "Unknown";
    }
}

uint8 Element_is_valid_type(ElementType type)
{
    return (type >= ELEMENT_RING && type < ELEMENT_COUNT);
}
    
//===================================================菜单系统===================================================

// UI常量定义 (与parameter_scheme.c保持一致)
#define ELEM_LINE_HEIGHT   18
#define ELEM_LEFT_MARGIN   10
#define ELEM_VALUE_X_OFFSET 130
#define ELEM_TITLE_Y       10
#define ELEM_START_Y       35
#define ELEM_LINES_PER_PAGE 12

// 元素管理状态枚举
typedef enum {
    ELEM_STATE_MAIN_MENU,       // 主菜单
    ELEM_STATE_VIEW_CURRENT,    // 查看当前配置
    ELEM_STATE_SET_COUNT,       // 设置元素数量
    ELEM_STATE_SELECT_ELEMENTS, // 选择元素类型
    ELEM_STATE_CONFIRM_SAVE     // 确认保存
} ElementMenuState;

// 静态变量
static ElementMenuState s_elem_state = ELEM_STATE_MAIN_MENU;
static uint8 s_selected_menu = 0;
static uint8 s_element_count = 1;
static uint8 s_current_pos = 0;
static ElementType s_new_sequence[MAX_ELEMENTS];
static uint8 s_ui_initialized = 0;

// 主菜单选项
static const char* elem_menu_items[] = {
    "1. View Current Config",
    "2. New Configuration", 
    "3. Reset to Default"
};
#define ELEM_MENU_COUNT 3

// 绘制UI框架和标题
static void draw_element_ui_frame(const char* title)
{
    ips200_clear();
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_TITLE_Y, title);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制主菜单
static void draw_main_menu(void)
{
    draw_element_ui_frame("Element Manager");
    
    for(uint8 i = 0; i < ELEM_MENU_COUNT; i++) {
        uint16 y_pos = ELEM_START_Y + i * ELEM_LINE_HEIGHT;
        
        if(i == s_selected_menu) {
            ips200_set_color(RGB565_BLUE, RGB565_BLACK);
        } else {
            ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        }
        
        ips200_show_string(ELEM_LEFT_MARGIN, y_pos, elem_menu_items[i]);
    }
    
    // 显示统计信息
    char info_str[40];
    sprintf(info_str, "Current: %d elements", g_element_sequence.count);
    ips200_set_color(RGB565_CYAN, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y + (ELEM_MENU_COUNT + 1) * ELEM_LINE_HEIGHT, info_str);
    
    // 按键提示
    ips200_set_color(RGB565_GRAY, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ips200_height_max - 40, "1:Up 2:Down 3:Select 4:Back");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 局部更新主菜单选择
static void update_main_menu_selection(uint8 old_selection, uint8 new_selection)
{
    // 恢复旧选择项的颜色
    if(old_selection < ELEM_MENU_COUNT) {
        uint16 old_y_pos = ELEM_START_Y + old_selection * ELEM_LINE_HEIGHT;
        ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        ips200_show_string(ELEM_LEFT_MARGIN, old_y_pos, elem_menu_items[old_selection]);
    }
    
    // 高亮新选择项
    if(new_selection < ELEM_MENU_COUNT) {
        uint16 new_y_pos = ELEM_START_Y + new_selection * ELEM_LINE_HEIGHT;
        ips200_set_color(RGB565_BLUE, RGB565_BLACK);
        ips200_show_string(ELEM_LEFT_MARGIN, new_y_pos, elem_menu_items[new_selection]);
    }
    
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制当前配置查看页面
static void draw_current_config(void)
{
    draw_element_ui_frame("Current Configuration");
    
    if(g_element_sequence.count == 0) {
        ips200_set_color(RGB565_RED, RGB565_BLACK);
        ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y, "No elements configured");
        ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    } else {
        uint8 lines_displayed = 0;
        for(uint8 i = 0; i < g_element_sequence.count && lines_displayed < ELEM_LINES_PER_PAGE; i++) {
            uint16 y_pos = ELEM_START_Y + lines_displayed * ELEM_LINE_HEIGHT;
            
            char display_str[50];
            sprintf(display_str, "%d. %s", i + 1, Element_get_name(g_element_sequence.sequence[i]));
            ips200_show_string(ELEM_LEFT_MARGIN, y_pos, display_str);
            lines_displayed++;
        }
    }
    
    // 按键提示
    ips200_set_color(RGB565_GRAY, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ips200_height_max - 40, "4:Back");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制数量设置页面
static void draw_count_setting(void)
{
    draw_element_ui_frame("Step 1: Set Element Count");
    
    char max_info[40];
    sprintf(max_info, "Max %d elements", MAX_ELEMENTS);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y, max_info);
    
    char count_str[40];
    sprintf(count_str, "Count: %d/%d", s_element_count, MAX_ELEMENTS);
    ips200_set_color(RGB565_CYAN, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y + 2 * ELEM_LINE_HEIGHT, count_str);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    
    // 按键提示
    ips200_set_color(RGB565_GRAY, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ips200_height_max - 40, "1:- 2:+ 3:Next 4:Cancel");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 局部更新数量显示
static void update_count_display(void)
{
    // 清除旧的数量显示区域（扩大清除范围以适应新格式）
    ips200_draw_line(ELEM_LEFT_MARGIN, ELEM_START_Y + 2 * ELEM_LINE_HEIGHT, 
                     ELEM_LEFT_MARGIN + 150, ELEM_START_Y + 2 * ELEM_LINE_HEIGHT + 16, RGB565_BLACK);
    
    char count_str[40];
    sprintf(count_str, "Count: %d/%d", s_element_count, MAX_ELEMENTS);
    ips200_set_color(RGB565_CYAN, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y + 2 * ELEM_LINE_HEIGHT, count_str);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制元素选择页面（初始绘制）
static void draw_element_selection(void)
{
    char title[50];
    sprintf(title, "Step 2: Position %d/%d", s_current_pos + 1, s_element_count);
    draw_element_ui_frame(title);
    
    const char* type_names[] = {"Ring", "Cross"};
    
    for(uint8 i = 0; i < 2; i++) {
        uint16 y_pos = ELEM_START_Y + i * ELEM_LINE_HEIGHT;
        
        if(i == 0) { // 默认选择第一个
            ips200_set_color(RGB565_BLUE, RGB565_BLACK);
        } else {
            ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        }
        
        char option_str[30];
        sprintf(option_str, "%d. %s", i + 1, type_names[i]);
        ips200_show_string(ELEM_LEFT_MARGIN, y_pos, option_str);
    }
    
    // 按键提示
    ips200_set_color(RGB565_GRAY, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ips200_height_max - 40, "1:Up 2:Down 3:Select 4:Back");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 局部更新元素选择高亮
static void update_element_selection(uint8 old_selection, uint8 new_selection)
{
    const char* type_names[] = {"Ring", "Cross"};
    
    // 恢复旧选择项的颜色
    if(old_selection < 2) {
        uint16 old_y_pos = ELEM_START_Y + old_selection * ELEM_LINE_HEIGHT;
        ips200_set_color(RGB565_WHITE, RGB565_BLACK);
        char option_str[30];
        sprintf(option_str, "%d. %s", old_selection + 1, type_names[old_selection]);
        ips200_show_string(ELEM_LEFT_MARGIN, old_y_pos, option_str);
    }
    
    // 高亮新选择项
    if(new_selection < 2) {
        uint16 new_y_pos = ELEM_START_Y + new_selection * ELEM_LINE_HEIGHT;
        ips200_set_color(RGB565_BLUE, RGB565_BLACK);
        char option_str[30];
        sprintf(option_str, "%d. %s", new_selection + 1, type_names[new_selection]);
        ips200_show_string(ELEM_LEFT_MARGIN, new_y_pos, option_str);
    }
    
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 更新元素选择页面标题
static void update_element_selection_title(void)
{
    // 清除标题区域
    ips200_draw_line(ELEM_LEFT_MARGIN, ELEM_TITLE_Y, 
                     ips200_width_max - ELEM_LEFT_MARGIN, ELEM_TITLE_Y + 16, RGB565_BLACK);
    
    char title[50];
    sprintf(title, "Step 2: Position %d/%d", s_current_pos + 1, s_element_count);
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_TITLE_Y, title);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制保存确认页面
static void draw_save_confirm(void)
{
    draw_element_ui_frame("Confirm Configuration");
    
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y, "New sequence:");
    
    uint8 lines_displayed = 0;
    for(uint8 i = 0; i < s_element_count && lines_displayed < ELEM_LINES_PER_PAGE - 2; i++) {
        uint16 y_pos = ELEM_START_Y + (i + 1) * ELEM_LINE_HEIGHT;
        
        char display_str[50];
        sprintf(display_str, "%d. %s", i + 1, Element_get_name(s_new_sequence[i]));
        ips200_show_string(ELEM_LEFT_MARGIN + 10, y_pos, display_str);
        lines_displayed++;
    }
    
    // 确认提示
    ips200_set_color(RGB565_YELLOW, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ELEM_START_Y + (s_element_count + 2) * ELEM_LINE_HEIGHT, "Save this configuration?");
    
    // 按键提示
    ips200_set_color(RGB565_GRAY, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, ips200_height_max - 40, "3:Save 4:Cancel");
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
}

// 绘制状态消息
static void draw_status_message(const char* message, uint16 color, uint16 delay_ms)
{
    ips200_clear();
    uint16 msg_y = ips200_height_max / 2 - 10;
    ips200_set_color(color, RGB565_BLACK);
    ips200_show_string(ELEM_LEFT_MARGIN, msg_y, message);
    ips200_set_color(RGB565_WHITE, RGB565_BLACK);
    system_delay_ms(delay_ms);
}

void element_menu_entry(void)
{
    key_flag = 0;
    if(!s_ui_initialized) {
        Element_flash_load();
        s_elem_state = ELEM_STATE_MAIN_MENU;
        s_selected_menu = 0;
        s_element_count = 1;
        s_current_pos = 0;
        s_ui_initialized = 1;
        draw_main_menu();
    }

    uint8 exit_flag = 0;
    uint8 selected_type = 0; // 用于元素选择状态
    
    while(!exit_flag)
    {
        if(key_flag) {
            uint8 key = key_flag;
            key_flag = 0;

            switch(s_elem_state)
            {
                case ELEM_STATE_MAIN_MENU:
                    switch(key) {
                        case Button_1: // 上
                            {
                                uint8 old_selection = s_selected_menu;
                                s_selected_menu = (s_selected_menu > 0) ? (s_selected_menu - 1) : (ELEM_MENU_COUNT - 1);
                                update_main_menu_selection(old_selection, s_selected_menu);
                            }
                            break;
                        case Button_2: // 下
                            {
                                uint8 old_selection = s_selected_menu;
                                s_selected_menu = (s_selected_menu < ELEM_MENU_COUNT - 1) ? (s_selected_menu + 1) : 0;
                                update_main_menu_selection(old_selection, s_selected_menu);
                            }
                            break;
                        case Button_3: // 选择
                            switch(s_selected_menu) {
                                case 0: // 查看当前配置
                                    s_elem_state = ELEM_STATE_VIEW_CURRENT;
                                    draw_current_config();
                                    break;
                                case 1: // 新建配置
                                    s_elem_state = ELEM_STATE_SET_COUNT;
                                    s_element_count = 1;
                                    draw_count_setting();
                                    break;
                                case 2: // 重置为默认
                                    Element_reset_to_default();
                                    Element_flash_save();
                                    draw_status_message("Reset to default!", RGB565_GREEN, 1500);
                                    draw_main_menu();
                                    break;
                            }
                            break;
                        case Button_4: // 退出
                            s_ui_initialized = 0;
                            exit_flag = 1;
                            break;
                    }
                    break;

                case ELEM_STATE_VIEW_CURRENT:
                    if(key == Button_4) { // 返回
                        s_elem_state = ELEM_STATE_MAIN_MENU;
                        draw_main_menu();
                    }
                    break;

                case ELEM_STATE_SET_COUNT:
                    switch(key) {
                        case Button_1: // 减少
                            if(s_element_count > 1) {
                                s_element_count--;
                                update_count_display();
                            }
                            break;
                        case Button_2: // 增加
                            if(s_element_count < MAX_ELEMENTS) {
                                s_element_count++;
                                update_count_display();
                            }
                            break;
                        case Button_3: // 下一步
                            s_elem_state = ELEM_STATE_SELECT_ELEMENTS;
                            s_current_pos = 0;
                            selected_type = 0;
                            draw_element_selection();
                            break;
                        case Button_4: // 取消
                            s_elem_state = ELEM_STATE_MAIN_MENU;
                            draw_main_menu();
                            break;
                    }
                    break;

                case ELEM_STATE_SELECT_ELEMENTS:
                    switch(key) {
                        case Button_1: // 上
                            {
                                uint8 old_selection = selected_type;
                                selected_type = (selected_type > 0) ? selected_type - 1 : 1;
                                update_element_selection(old_selection, selected_type);
                            }
                            break;
                        case Button_2: // 下
                            {
                                uint8 old_selection = selected_type;
                                selected_type = (selected_type < 1) ? selected_type + 1 : 0;
                                update_element_selection(old_selection, selected_type);
                            }
                            break;
                        case Button_3: // 选择
                            {
                                ElementType types[] = {ELEMENT_RING, ELEMENT_CROSS};
                                s_new_sequence[s_current_pos] = types[selected_type];
                                s_current_pos++;
                                
                                if(s_current_pos >= s_element_count) {
                                    // 所有元素选择完成
                                    s_elem_state = ELEM_STATE_CONFIRM_SAVE;
                                    draw_save_confirm();
                                } else {
                                    // 继续选择下一个元素 - 局部更新
                                    uint8 old_selected = selected_type;
                                    selected_type = 0;
                                    update_element_selection_title();  // 更新标题
                                    update_element_selection(old_selected, selected_type);  // 重置选择
                                }
                            }
                            break;
                        case Button_4: // 返回
                            if(s_current_pos > 0) {
                                s_current_pos--;
                                update_element_selection_title();  // 局部更新标题
                                // 保持当前选择高亮不变
                            } else {
                                s_elem_state = ELEM_STATE_SET_COUNT;
                                draw_count_setting();
                            }
                            break;
                    }
                    break;

                case ELEM_STATE_CONFIRM_SAVE:
                    switch(key) {
                        case Button_3: // 保存
                            Element_set_sequence(s_element_count, s_new_sequence);
                            Element_flash_save();
                            draw_status_message("Configuration Saved!", RGB565_GREEN, 1500);
                            s_elem_state = ELEM_STATE_MAIN_MENU;
                            draw_main_menu();
                            break;
                        case Button_4: // 取消
                            s_elem_state = ELEM_STATE_MAIN_MENU;
                            draw_main_menu();
                            break;
                    }
                    break;
            }
        }
        system_delay_ms(20);
    }
    key_flag = Button_4; // 通知上层菜单退出
} 