#ifndef PANTILT_MESSAGE_H
#define PANTILT_MESSAGE_H

/* Shared by the M7 firmware and the kernel driver. */
#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

#define PT_PROTOCOL_VERSION 0x01

#define PT_OP_MOVE 0x00
#define PT_OP_CTRL 0x01
#define PT_OP_PROBE 0x02
#define PT_OP_SPEED 0x03
#define PT_OP_TELEMETRY 0x80

#define PT_CTRL_ENABLE 0x01
#define PT_CTRL_DISABLE 0x02
#define PT_CTRL_HOME 0x03

#define PT_STATUS_ENABLED (1u << 0)
#define PT_STATUS_SERVO_ERROR (1u << 1)

typedef struct
{
    uint8_t version;
    uint8_t opcode;
    uint16_t sequence;
} pt_header_t;

typedef struct
{
    int32_t pan_cdeg;
    int32_t tilt_cdeg;
} pt_position_payload_t;

typedef struct
{
    uint8_t ctrl;
    uint8_t reserved_0;
    uint16_t reserved_1;
} pt_ctrl_payload_t;

typedef struct
{
    int32_t pan_step_cdeg;
    int32_t tilt_step_cdeg;
} pt_speed_payload_t;

typedef struct
{
    pt_header_t header;
    union
    {
        pt_position_payload_t position;
        pt_ctrl_payload_t ctrl;
        pt_speed_payload_t speed;
    } payload;
} pt_cmd_t;

typedef struct
{
    pt_header_t header;// 4
    uint32_t timestamp_ms; // 4
    int32_t pan_cdeg; // 4
    int32_t tilt_cdeg; //4
    uint16_t status; //2
    uint16_t reserved; // 2
} pt_tel_t;

_Static_assert(sizeof(pt_header_t) == 4,
               "pt_header_t does not match spec");
_Static_assert(sizeof(pt_position_payload_t) == 8,
               "pt_position_payload_t does not match spec");
_Static_assert(sizeof(pt_ctrl_payload_t) == 4,
              "pt_ctrl_payload_t does not match spec");
_Static_assert(sizeof(pt_speed_payload_t) == 8,
               "pt_speed_payload_t does not match spec");
_Static_assert(sizeof(pt_cmd_t) == 12,
               "pt_cmd_t does not match spec");
_Static_assert(sizeof(pt_tel_t) == 20,
               "pt_tel_t does not match spec");


#endif /* PANTILT_MESSAGE_H */
