#ifndef IKOS_PROTOCOL_MQTT_LEGACY_H
#define IKOS_PROTOCOL_MQTT_LEGACY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "ikos_protocol_message.h"

#define IKP_MQTT_IMEI_MAX_LEN   24U
#define IKP_MQTT_CHANNEL_MAX_LEN 16U

typedef enum
{
    IKP_MQTT_TOPIC_INVALID = 0,
    IKP_MQTT_TOPIC_CMD,
    IKP_MQTT_TOPIC_CMD_CHANNEL
} ikp_mqtt_topic_type_t;

typedef enum
{
    IKP_MQTT_CMD_INVALID = 0,

    /* cmd/channel/{channel} */
    IKP_MQTT_CMD_CHANNEL_START_SIMPLE,
    IKP_MQTT_CMD_CHANNEL_STOP_SIMPLE,
    IKP_MQTT_CMD_CHANNEL_TIMED,

    /* cmd */
    IKP_MQTT_CMD_ROOT_OPERATOR_SCAN,
    IKP_MQTT_CMD_ROOT_OPERATOR_CONNECT,
    IKP_MQTT_CMD_ROOT_TMQTT,
    IKP_MQTT_CMD_ROOT_TEST_CHANNELS,
    IKP_MQTT_CMD_ROOT_RESET,
    IKP_MQTT_CMD_ROOT_METEO_ENABLE,
    IKP_MQTT_CMD_ROOT_METEO_DISABLE,
    IKP_MQTT_CMD_ROOT_SET_NMOD,
    IKP_MQTT_CMD_ROOT_MODBUS_READDRESS,
    IKP_MQTT_CMD_ROOT_TELEMETRY
} ikp_mqtt_legacy_cmd_t;

typedef struct
{
    ikp_mqtt_topic_type_t topic_type;
    ikp_mqtt_legacy_cmd_t cmd_type;

    char imei[IKP_MQTT_IMEI_MAX_LEN];
    char channel_str[IKP_MQTT_CHANNEL_MAX_LEN];

    bool is_expansion;
    uint8_t channel;
    uint8_t exp_module;
    uint8_t exp_relay;
} ikp_mqtt_legacy_info_t;

bool ikp_mqtt_legacy_parse(const char *topic, const char *data, ikp_msg_t *msg);
void ikp_mqtt_legacy_run_tests(void);

#ifdef __cplusplus
}
#endif

#endif