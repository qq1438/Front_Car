#ifndef _ELEMENT_MANAGER_H_
#define _ELEMENT_MANAGER_H_

#include "zf_common_headfile.h"

//===================================================元素类型定义===================================================

// 元素类型枚举
typedef enum {
    ELEMENT_RING = 1,           // 环岛
    ELEMENT_CROSS,              // 十字路口
    ELEMENT_COUNT               // 元素总数（用于数组大小）
} ElementType;

// 简化后不再需要复杂的配置结构

//===================================================存储相关定义===================================================

#define MAX_ELEMENTS 30         // 最大元素数量
#define ELEMENT_FLASH_PAGE 5    // 元素配置存储的Flash页面索引
#define ELEMENT_NAME_LEN 16     // 元素名称最大长度

// 元素序列存储结构
typedef struct {
    uint8 count;                        // 当前元素数量
    ElementType sequence[MAX_ELEMENTS]; // 元素检测顺序
    uint32 checksum;                    // 数据校验和
} ElementSequence;

//===================================================全局变量声明===================================================

extern ElementSequence g_element_sequence;
extern bool forward_direction;

//===================================================函数声明===================================================

// Flash存储相关函数
void Element_flash_save(void);
void Element_flash_load(void);
void Element_reset_to_default(void);

// 元素序列设置函数
void Element_set_sequence(uint8 count, ElementType* sequence);

// 菜单相关函数
void element_menu_entry(void);

// 元素获取函数
uint8 Element_get_count(void);
ElementType Element_get_type_at(uint8 index);
uint8 Element_get_current_index(void);

// 工具函数
uint8 Element_is_valid_type(ElementType type);
const char* Element_get_name(ElementType type);


#endif // _ELEMENT_MANAGER_H_ 