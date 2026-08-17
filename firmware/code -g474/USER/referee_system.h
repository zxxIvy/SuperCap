/*****************************************************************
**                大连理工大学 凌BUG战队
**    没有什么难题是一个通宵解决不了的，如果有那就整两个！
**---------------------------------------------------------------
** 项目名称：   mxdemo_std_robot
** 日    期：   2021-04-15
** 作    者：   MasterWang
**---------------------------------------------------------------
** 文 件 名：   referee_system.h
** 文件说明：   裁判系统协议解析和客户端UI绘制
*****************************************************************/
#ifndef REFEREE_SYSTEM_H
#define REFEREE_SYSTEM_H

/*---------------------INCLUDES----------------------*/
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*---------------------DEFINES-----------------------*/
#define REFEREE_FIFO_BUF_NUM 8
#define REFEREE_FIFO_BUF_LEN 1024

// ID
#define RED_HERO_1_ROBOT 1
#define RED_ENGINEER_2_ROBOT 2
#define RED_INFANTRY_3_ROBOT 3
#define RED_INFANTRY_4_ROBOT 4
#define RED_INFANTRY_5_ROBOT 5
#define RED_AERIAL_6_ROBOT 6
#define RED_SENTRY_7_ROBOT 7
#define RED_DARTLAUNCH_8 8
#define RED_RADAR_9 9

#define RED_HERO_1_CLIENT 0x0101      // 257
#define RED_ENGINEER_2_CLIENT 0x0102  // 258
#define RED_INFANTRY_3_CLIENT 0x0103  // 259
#define RED_INFANTRY_4_CLIENT 0x0104  // 260
#define RED_INFANTRY_5_CLIENT 0x0105  // 261
#define RED_AERIAL_6_CLIENT 0x0106    // 262

#define BLUE_HERO_1_ROBOT 101
#define BLUE_ENGINEER_2_ROBOT 102
#define BLUE_INFANTRY_3_ROBOT 103
#define BLUE_INFANTRY_4_ROBOT 104
#define BLUE_INFANTRY_5_ROBOT 105
#define BLUE_AERIAL_6_ROBOT 106
#define BLUE_SENTRY_7_ROBOT 107
#define BLUE_DARTLAUNCH_8 108
#define BLUE_RADAR_9 109

#define BLUE_HERO_1_CLIENT 0x0165      // 357
#define BLUE_ENGINEER_2_CLIENT 0x0166  // 358
#define BLUE_INFANTRY_3_CLIENT 0x0167  // 359
#define BLUE_INFANTRY_4_CLIENT 0x0168  // 360
#define BLUE_INFANTRY_5_CLIENT 0x0169  // 361
#define BLUE_AERIAL_6_CLIENT 0x016A    // 362

// CLIENT UI
#define UI_OPERATE_ADD 1
#define UI_OPERATE_UPDATE 2

#define UI_COLOR_RED_BLUE 0
#define UI_COLOR_YELLOW 1
#define UI_COLOR_GREEN 2
#define UI_COLOR_ORANGE 3
#define UI_COLOR_VIOLETRED 4
#define UI_COLOR_PINK 5
#define UI_COLOR_BLUEGREEN 6
#define UI_COLOR_BLACK 7
#define UI_COLOR_WHITE 8

/*---------------------STRUCTS-----------------------*/
//帧头
typedef struct
{
  uint8_t sof;
  uint16_t data_length;
  uint8_t seq;
  uint8_t crc8;
} frame_header_t;

// 0x0001,1Hz,比赛状态数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t game_type : 4;
  uint8_t game_progress : 4;
  uint16_t stage_remain_time;
  uint64_t SyncTimeStamp;
} ext_game_status_t;

// 0x0002,比赛结束后发送,比赛结果数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t winner;
} ext_game_result_t;

// 0x0003,1Hz,比赛机器人血量数据
typedef struct
{
  uint32_t recv_cnt;
  uint16_t red_1_robot_HP;
  uint16_t red_2_robot_HP;
  uint16_t red_3_robot_HP;
  uint16_t red_4_robot_HP;
  uint16_t red_5_robot_HP;
  uint16_t red_7_robot_HP;
  uint16_t red_outpost_HP;
  uint16_t red_base_HP;
  uint16_t blue_1_robot_HP;
  uint16_t blue_2_robot_HP;
  uint16_t blue_3_robot_HP;
  uint16_t blue_4_robot_HP;
  uint16_t blue_5_robot_HP;
  uint16_t blue_7_robot_HP;
  uint16_t blue_outpost_HP;
  uint16_t blue_base_HP;
} ext_game_robot_HP_t;

// 0x0004,飞镖发射后发送,飞镖发射状态数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t dart_belong;
  uint16_t stage_remaining_time;
} ext_dart_status_t;

// 0x0005,1Hz,人工智能挑战赛加成与惩罚区状态
typedef struct
{
  uint32_t recv_cnt;
  uint8_t F1_zone_status : 1;
  uint8_t F1_zone_buff_debuff_status : 3;
  uint8_t F2_zone_status : 1;
  uint8_t F2_zone_buff_debuff_status : 3;
  uint8_t F3_zone_status : 1;
  uint8_t F3_zone_buff_debuff_status : 3;
  uint8_t F4_zone_status : 1;
  uint8_t F4_zone_buff_debuff_status : 3;
  uint8_t F5_zone_status : 1;
  uint8_t F5_zone_buff_debuff_status : 3;
  uint8_t F6_zone_status : 1;
  uint8_t F6_zone_buff_debuff_status : 3;
  uint16_t red1_bullet_left;
  uint16_t red2_bullet_left;
  uint16_t blue1_bullet_left;
  uint16_t blue2_bullet_left;
} ext_ICRA_buff_debuff_zone_status_t;

// 0x0101,事件改变后发送,场地事件数据
typedef struct
{
  uint32_t recv_cnt;
  uint32_t event_type;
} ext_event_data_t;

// 0x0102,动作改变后发送,场地补给站动作标识数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t supply_projectile_id;
  uint8_t supply_robot_id;
  uint8_t supply_projectile_step;
  uint8_t supply_projectile_num;
} ext_supply_projectile_action_t;

// 0x0104,警告发生后发送,裁判警告信息
typedef struct
{
  uint32_t recv_cnt;
  uint8_t level;
  uint8_t foul_robot_id;
} ext_referee_warning_t;

// 0x0105,1Hz,飞镖发射口倒计时
typedef struct
{
  uint32_t recv_cnt;
  uint8_t dart_remaining_time;
} ext_dart_remaining_time_t;

// 0x0201,10Hz,机器人状态数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t robot_id;
  uint8_t robot_level;
  uint16_t remain_HP;
  uint16_t max_HP;
  uint16_t shooter_id1_17mm_cooling_rate;
  uint16_t shooter_id1_17mm_cooling_limit;
  uint16_t shooter_id1_17mm_speed_limit;
  uint16_t shooter_id2_17mm_cooling_rate;
  uint16_t shooter_id2_17mm_cooling_limit;
  uint16_t shooter_id2_17mm_speed_limit;
  uint16_t shooter_id1_42mm_cooling_rate;
  uint16_t shooter_id1_42mm_cooling_limit;
  uint16_t shooter_id1_42mm_speed_limit;
  uint16_t chassis_power_limit;
  uint8_t mains_power_gimbal_output : 1;
  uint8_t mains_power_chassis_output : 1;
  uint8_t mains_power_shooter_output : 1;
  uint8_t update;
} ext_game_robot_status_t;

// 0x0202,50Hz,实时功率热量数据
typedef struct
{
  uint32_t recv_cnt;
  uint16_t chassis_volt;
  uint16_t chassis_current;
  float chassis_power;
  uint16_t chassis_power_buffer;
  uint16_t shooter_id1_17mm_cooling_heat;
  uint16_t shooter_id2_17mm_cooling_heat;
  uint16_t shooter_id1_42mm_cooling_heat;
} ext_power_heat_data_t;

// 0x0203,10Hz,机器人位置数据
typedef struct
{
  uint32_t recv_cnt;
  float x;
  float y;
  float z;
  float yaw;
} ext_game_robot_pos_t;

// 0x0204,增益状态改变后发送,机器人增益数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t power_rune_buff;
} ext_buff_t;

// 0x0205,10Hz,空中机器人能量状态数据,仅空中机器人
typedef struct
{
  uint32_t recv_cnt;
  uint8_t attack_time;
} ext_aerial_robot_energy_t;

// 0x0206,伤害发生后发送,伤害状态数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t armor_id : 4;
  uint8_t hurt_type : 4;
} ext_robot_hurt_t;

// 0x0207,子弹发射后发送,实时射击数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t bullet_type;
  uint8_t shooter_id;
  uint8_t bullet_freq;
  float bullet_speed;
} ext_shoot_data_t;

// 0x0208,1Hz,子弹剩余发射数
typedef struct
{
  uint32_t recv_cnt;
  uint16_t bullet_remaining_num_17mm;
  uint16_t bullet_remaining_num_42mm;
  uint16_t coin_remaining_num;
} ext_bullet_remaining_t;

// 0x0209,1Hz,机器人RFID状态数据
typedef struct
{
  uint32_t recv_cnt;
  uint32_t rfid_status;
} ext_rfid_status_t;

// 0x020A,10Hz,飞镖机器人客户端指令数据
typedef struct
{
  uint32_t recv_cnt;
  uint8_t dart_launch_opening_status;
  uint8_t dart_attack_target;
  uint16_t target_change_time;
  uint8_t first_dart_speed;
  uint8_t second_dart_speed;
  uint8_t third_dart_speed;
  uint8_t fourth_dart_speed;
  uint16_t last_dart_launch_time;
  uint16_t operate_launch_cmd_time;
} ext_dart_client_cmd_t;

//机器人裁判系统获取总状态数据
typedef struct
{
  ext_game_status_t game_status;                                    // 0x0001
  ext_game_result_t game_result;                                    // 0x0002
  ext_game_robot_HP_t game_robot_HP;                                // 0x0003
  ext_dart_status_t dart_status;                                    // 0x0004
  ext_ICRA_buff_debuff_zone_status_t ICRA_buff_debuff_zone_status;  // 0x0005

  ext_event_data_t event_data;                              // 0x0101
  ext_supply_projectile_action_t supply_projectile_action;  // 0x0102
  ext_referee_warning_t referee_warning;                    // 0x0104
  ext_dart_remaining_time_t dart_remaining_time;            // 0x0105

  ext_game_robot_status_t game_robot_status;      // 0x0201
  ext_power_heat_data_t power_heat_data;          // 0x0202
  ext_game_robot_pos_t game_robot_pos;            // 0x0203
  ext_buff_t buff;                                // 0x0204
  ext_aerial_robot_energy_t aerial_robot_energy;  // 0x0205
  ext_robot_hurt_t robot_hurt;                    // 0x0206
  ext_shoot_data_t shoot_data;                    // 0x0207
  ext_bullet_remaining_t bullet_remaining;        // 0x0208
  ext_rfid_status_t rfid_status;                  // 0x0209
  ext_dart_client_cmd_t dart_client_cmd;          // 0x020A

  uint32_t cmd_error_count[6];  // 0-seq_num error; 1-frame_header & length error; 2-head_crc8
                                // error; 3-package length error; 4-package_crc16 error; 5-cmd error

} RobotRefereeStatus_t;

typedef struct
{
  uint8_t fifo[REFEREE_FIFO_BUF_NUM][REFEREE_FIFO_BUF_LEN + 2U];
  uint8_t fifo_count;
  uint8_t fifo_head;
  uint8_t fifo_tail;
  uint8_t sequence;
  uint32_t dropped_segments;
  RobotRefereeStatus_t status;
} RefereeSystem;

// 0x0301,发送方机器人触发，机器人间交互数据
typedef struct
{
  uint16_t data_cmd_id;
  uint16_t sender_ID;
  uint16_t receiver_ID;
} ext_student_interactive_header_data_t;

//删除图形
typedef struct
{
  uint8_t operate_type;
  uint8_t layer;
} ext_client_custom_graphic_delete_t;

//图形数据
typedef struct
{
  uint8_t graphic_name[3];
  uint32_t operate_tpye : 3;
  uint32_t graphic_tpye : 3;
  uint32_t layer : 4;
  uint32_t color : 4;
  uint32_t start_angle : 9;
  uint32_t end_angle : 9;
  uint32_t width : 10;
  uint32_t start_x : 11;
  uint32_t start_y : 11;
  union
  {
    struct
    {
      uint32_t radius : 10;
      uint32_t end_x : 11;
      uint32_t end_y : 11;
    } value;
    float float_value;
    int32_t int32_value;
  } graphic_config_3;
} graphic_data_struct_t;

/*---------------------DECLARES----------------------*/
void referee_system_init(RefereeSystem* system);
void referee_system_push_dma_span(RefereeSystem* system, const uint8_t* data, uint16_t buffer_size,
                                  uint16_t start_position, uint16_t end_position);
void referee_system_parse_next(RefereeSystem* system);
const RobotRefereeStatus_t* referee_system_status(const RefereeSystem* system);

uint8_t referee_crc8_compute(const uint8_t* message, size_t length, uint8_t initial_value);
bool referee_crc8_verify(const uint8_t* message, size_t length);
void referee_crc8_append(uint8_t* message, size_t length);
uint16_t referee_crc16_compute(const uint8_t* message, size_t length, uint16_t initial_value);
bool referee_crc16_verify(const uint8_t* message, size_t length);
void referee_crc16_append(uint8_t* message, size_t length);

#endif  // REFEREE_SYSTEM_H
