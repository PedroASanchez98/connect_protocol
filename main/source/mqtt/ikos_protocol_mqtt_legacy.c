/**
 * @file ikos_protocol_mqtt_legacy.c
 * @brief Traductor MQTT legado -> mensaje interno IKP
 *
 * Implementación mínima funcional:
 * - Topic raíz:        ikos/node/{imei}/cmd
 * - Topic por canal:   ikos/node/{imei}/cmd/channel/{N_CH}
 *
 * Soporta por ahora:
 * - cmd/channel/{N_CH} con payload "1"  -> ON
 * - cmd/channel/{N_CH} con payload "3"  -> OFF
 *
 * Quedan preparadas las ramas para ampliar después con:
 * - /CMD:20
 * - /CMD:30/&tmqtt={}
 * - /CMD:{Y}/...
 * - testchn, rst, em=, nmod=, etc.
 */

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <ctype.h>

#include "ikos_protocol_mqtt_legacy.h"
#include "ikos_protocol_core.h"
#include "ikos_protocol_fields.h"
#include "ikos_protocol_payloads.h"
#include "ikos_protocol_message.h"

/* ============================================================
 *  PRIVATE CONSTANTS
 * ============================================================ */

#define IKP_MQTT_TOKEN_MAX_LEN   32U
#define IKP_MQTT_IMEI_MAX_LEN    24U

/* ============================================================
 *  PRIVATE HELPERS
 * ============================================================ */

/**
 * @brief Copia un segmento [start, end) a un buffer terminado en '\0'
 */
static bool ikp_copy_token(const char *start, const char *end, char *dst, size_t dst_size)
{
    size_t len;

    if (start == NULL || end == NULL || dst == NULL || dst_size == 0U)
    {
        return false;
    }

    if (end < start)
    {
        return false;
    }

    len = (size_t)(end - start);

    if (len == 0U || len >= dst_size)
    {
        return false;
    }

    memcpy(dst, start, len);
    dst[len] = '\0';

    return true;
}

/**
 * @brief Extrae el último token del topic tras la última '/'
 *
 * Ejemplo:
 *   "ikos/node/123/cmd/channel/3" -> "3"
 */
static bool ikp_get_last_topic_token(const char *topic, char *token, size_t token_size)
{
    const char *last_slash;

    if (topic == NULL || token == NULL)
    {
        return false;
    }

    last_slash = strrchr(topic, '/');
    if (last_slash == NULL)
    {
        return false;
    }

    last_slash++; /* avanzar tras '/' */

    if (*last_slash == '\0')
    {
        return false;
    }

    if (strlen(last_slash) >= token_size)
    {
        return false;
    }

    strcpy(token, last_slash);
    return true;
}

/**
 * @brief Comprueba si el topic es de canal:
 *        ikos/node/{imei}/cmd/channel/{N_CH}
 */
static bool ikp_is_channel_topic(const char *topic)
{
    return (topic != NULL && strstr(topic, "/cmd/channel/") != NULL);
}

/**
 * @brief Comprueba si el topic es raíz:
 *        ikos/node/{imei}/cmd
 */
static bool ikp_is_root_cmd_topic(const char *topic)
{
    size_t len;

    if (topic == NULL)
    {
        return false;
    }

    len = strlen(topic);

    if (len < 4U)
    {
        return false;
    }

    return (strcmp(topic + len - 4U, "/cmd") == 0);
}

/**
 * @brief Intenta extraer el IMEI desde:
 *        ikos/node/{imei}/...
 *
 * No es obligatorio para el MVP, pero deja el parser ordenado.
 */
static bool ikp_extract_imei(const char *topic, char *imei, size_t imei_size)
{
    const char *p_node;
    const char *p_imei_start;
    const char *p_imei_end;

    if (topic == NULL || imei == NULL || imei_size == 0U)
    {
        return false;
    }

    p_node = strstr(topic, "ikos/node/");
    if (p_node == NULL)
    {
        return false;
    }

    p_imei_start = p_node + strlen("ikos/node/");
    p_imei_end = strchr(p_imei_start, '/');

    if (p_imei_end == NULL)
    {
        return false;
    }

    return ikp_copy_token(p_imei_start, p_imei_end, imei, imei_size);
}

/**
 * @brief Parsea un canal simple decimal: 1,2,3...
 *
 * No parsea aún formato expansión "(1-3)".
 */
static bool ikp_parse_decimal_channel(const char *token, uint8_t *channel)
{
    char *endptr;
    long value;

    if (token == NULL || channel == NULL)
    {
        return false;
    }

    if (*token == '\0')
    {
        return false;
    }

    value = strtol(token, &endptr, 10);

    if (*endptr != '\0')
    {
        return false;
    }

    if (value < 0 || value > 255)
    {
        return false;
    }

    *channel = (uint8_t)value;
    return true;
}

/**
 * @brief Parsea canales de expansión en formato "(nmod-nrel)"
 *
 * Ejemplo: "(1-3)"
 *
 * Para el MVP no construye aún un target final distinto, solo valida
 * que el formato es correcto.
 */
static bool ikp_parse_expansion_channel(const char *token, uint8_t *module, uint8_t *relay)
{
    int mod;
    int rel;

    if (token == NULL || module == NULL || relay == NULL)
    {
        return false;
    }

    if (sscanf(token, "(%d-%d)", &mod, &rel) != 2)
    {
        return false;
    }

    if (mod < 1 || mod > 255 || rel < 1 || rel > 255)
    {
        return false;
    }

    *module = (uint8_t)mod;
    *relay = (uint8_t)rel;
    return true;
}

/**
 * @brief Traduce payload legado a estado interno (modo estricto)
 *
 * SOLO acepta:
 *  - "1" -> ON
 *  - "3" -> OFF
 *
 * Todo lo demás se rechaza.
 */
static bool ikp_parse_simple_state(const char *data, uint8_t *state)
{
    long value;
    char *endptr;

    if (data == NULL || state == NULL)
    {
        return false;
    }

    if (data[0] == '\0')
    {
        return false;
    }

    if (isspace((unsigned char)data[0]))
    {
        return false;
    }

    value = strtol(data, &endptr, 10);

    if (*endptr != '\0')
    {
        return false;
    }

    switch (value)
    {
        case 1:
            *state = 1U;
            return true;

        case 3:
            *state = 0U;
            return true;

        default:
            return false;
    }
}

/* ============================================================
 *  PRIVATE BUILDERS
 * ============================================================ */

/**
 * @brief Construye mensaje para relé local
 */
static bool ikp_build_local_relay_msg(ikp_msg_t *msg, uint8_t channel, uint8_t state)
{
    ikp_set_state_u8_t payload;

    if (msg == NULL)
    {
        return false;
    }

    payload.state = state;

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_RLY,
        IKP_OP_SET,
        channel,
        IKP_RLY_STATE
    );

    return ikp_msg_set_payload(msg, &payload, sizeof(payload));
}

/**
 * @brief Construye mensaje para relé de expansión
 *
 * De momento:
 * - class = IKP_CLASS_EXP_RLY
 * - target = relay
 * - el módulo aún no se codifica en payload
 *
 * Esto te deja el flujo funcionando y luego decidimos la codificación
 * definitiva módulo/relé.
 */
static bool ikp_build_exp_relay_msg(ikp_msg_t *msg, uint8_t module, uint8_t relay, uint8_t state)
{
    ikp_set_state_u8_t payload;

    (void)module; /* reservado para la siguiente iteración */

    if (msg == NULL)
    {
        return false;
    }

    payload.state = state;

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_EXP_RLY,
        IKP_OP_SET,
        relay,
        IKP_RLY_STATE
    );

    return ikp_msg_set_payload(msg, &payload, sizeof(payload));
}

/**
 * @brief Comprueba coincidencia exacta de string
 */
static bool ikp_str_eq(const char *a, const char *b)
{
    return (a != NULL && b != NULL && strcmp(a, b) == 0);
}

/**
 * @brief Parsea "key=value" con valor uint8 decimal en rango [min, max]
 *
 * Ejemplo:
 *   key="nmod", data="nmod=4" -> value=4
 */
static bool ikp_parse_key_u8(const char *data,
                             const char *key,
                             uint8_t min_value,
                             uint8_t max_value,
                             uint8_t *value_out)
{
    size_t key_len;
    const char *p_value;
    char *endptr;
    long value;

    if (data == NULL || key == NULL || value_out == NULL)
    {
        return false;
    }

    key_len = strlen(key);

    if (strncmp(data, key, key_len) != 0)
    {
        return false;
    }

    if (data[key_len] != '=')
    {
        return false;
    }

    p_value = data + key_len + 1U;

    if (*p_value == '\0')
    {
        return false;
    }

    value = strtol(p_value, &endptr, 10);

    if (*endptr != '\0')
    {
        return false;
    }

    if (value < (long)min_value || value > (long)max_value)
    {
        return false;
    }

    *value_out = (uint8_t)value;
    return true;
}

/**
 * @brief Construye comando root sin payload
 */
static bool ikp_build_root_cmd_no_payload(ikp_msg_t *msg, ikp_op_t op, uint8_t field)
{
    if (msg == NULL)
    {
        return false;
    }

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_SYS,
        op,
        IKP_TARGET_SELF,
        field
    );

    return true;
}

/**
 * @brief Construye comando root con payload estado ON/OFF
 */
static bool ikp_build_root_state_cmd(ikp_msg_t *msg, uint8_t field, uint8_t state)
{
    ikp_set_state_u8_t payload;

    if (msg == NULL)
    {
        return false;
    }

    payload.state = state;

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_SYS,
        IKP_OP_SET,
        IKP_TARGET_SELF,
        field
    );

    return ikp_msg_set_payload(msg, &payload, sizeof(payload));
}

/**
 * @brief Construye comando root con payload uint8 genérico
 */
static bool ikp_build_root_u8_cmd(ikp_msg_t *msg, uint8_t field, uint8_t value)
{
    ikp_set_u8_t payload;

    if (msg == NULL)
    {
        return false;
    }

    payload.value = value;

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_SYS,
        IKP_OP_SET,
        IKP_TARGET_SELF,
        field
    );

    return ikp_msg_set_payload(msg, &payload, sizeof(payload));
}

static bool ikp_parse_u16_strict_range(const char *text,
                                       uint16_t min_value,
                                       uint16_t max_value,
                                       uint16_t *value_out)
{
    char *endptr;
    long value;

    if (text == NULL || value_out == NULL)
    {
        return false;
    }

    if (*text == '\0')
    {
        return false;
    }

    if (isspace((unsigned char)text[0]))
    {
        return false;
    }

    value = strtol(text, &endptr, 10);

    if (*endptr != '\0')
    {
        return false;
    }

    if (value < (long)min_value || value > (long)max_value)
    {
        return false;
    }

    *value_out = (uint16_t)value;
    return true;
}

static bool ikp_get_param_value(const char *data,
                                const char *key,
                                char *out,
                                size_t out_size)
{
    const char *p;
    const char *value_start;
    const char *value_end;
    size_t key_len;

    if (data == NULL || key == NULL || out == NULL || out_size == 0U)
    {
        return false;
    }

    key_len = strlen(key);
    p = strstr(data, key);

    if (p == NULL)
    {
        return false;
    }

    if (p != data && p[-1] != '&' && p[-1] != '/')
    {
        return false;
    }

    if (strncmp(p, key, key_len) != 0)
    {
        return false;
    }

    if (p[key_len] != '=')
    {
        return false;
    }

    value_start = p + key_len + 1U;
    value_end = strchr(value_start, '&');

    if (value_end == NULL)
    {
        value_end = data + strlen(data);
    }

    if (value_end <= value_start)
    {
        return false;
    }

    return ikp_copy_token(value_start, value_end, out, out_size);
}

static bool ikp_parse_cmd20_scan(const char *data)
{
    return ikp_str_eq(data, "/CMD:20");
}

static bool ikp_parse_cmd20_select(const char *data, ikp_operator_select_t *payload)
{
    char op[sizeof(payload->op)];
    char id[sizeof(payload->id)];

    if (data == NULL || payload == NULL)
    {
        return false;
    }

    if (strncmp(data, "/CMD:20/R/&", 11U) != 0)
    {
        return false;
    }

    if (!ikp_get_param_value(data, "OP", op, sizeof(op)))
    {
        return false;
    }

    if (!ikp_get_param_value(data, "ID", id, sizeof(id)))
    {
        return false;
    }

    if (strstr(data, "&OP=") == NULL || strstr(data, "&ID=") == NULL)
    {
        return false;
    }

    memset(payload, 0, sizeof(*payload));
    strcpy(payload->op, op);
    strcpy(payload->id, id);

    return true;
}

static bool ikp_parse_cmd30_tmqtt(const char *data, uint16_t *tmqtt)
{
    char tmqtt_str[16];

    if (data == NULL || tmqtt == NULL)
    {
        return false;
    }

    if (strncmp(data, "/CMD:30/&", 9U) != 0)
    {
        return false;
    }

    if (!ikp_get_param_value(data, "tmqtt", tmqtt_str, sizeof(tmqtt_str)))
    {
        return false;
    }

    return ikp_parse_u16_strict_range(tmqtt_str, 0U, 3600U, tmqtt);
}

static bool ikp_build_root_operator_select_cmd(ikp_msg_t *msg,
                                               const ikp_operator_select_t *payload)
{
    if (msg == NULL || payload == NULL)
    {
        return false;
    }

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_SYS,
        IKP_OP_SET,
        IKP_TARGET_SELF,
        IKP_SYS_OPERATOR_SELECT
    );

    return ikp_msg_set_payload(msg, payload, sizeof(*payload));
}

static bool ikp_build_cfg_u16_cmd(ikp_msg_t *msg, uint8_t field, uint16_t value)
{
    ikp_set_u16_t payload;

    if (msg == NULL)
    {
        return false;
    }

    payload.value = value;

    ikp_msg_build_cmd(
        msg,
        IKP_ADDR_SERVER,
        IKP_ADDR_CORE,
        IKP_CLASS_CFG,
        IKP_OP_SET,
        IKP_TARGET_SELF,
        field
    );

    return ikp_msg_set_payload(msg, &payload, sizeof(payload));
}
/* ============================================================
 *  PUBLIC API
 * ============================================================ */

bool ikp_mqtt_legacy_parse(const char *topic, const char *data, ikp_msg_t *msg)
{
    char imei[IKP_MQTT_IMEI_MAX_LEN] = {0};
    char channel_token[IKP_MQTT_TOKEN_MAX_LEN] = {0};
    uint8_t channel;
    uint8_t module;
    uint8_t relay;
    uint8_t state;

    if (topic == NULL || data == NULL || msg == NULL)
    {
        return false;
    }

    ikp_msg_init(msg);

    /* Validación mínima del prefijo ikos/node/{imei}/... */
    if (!ikp_extract_imei(topic, imei, sizeof(imei)))
    {
        return false;
    }

    /* ========================================================
     *  TOPIC POR CANAL: ikos/node/{imei}/cmd/channel/{N_CH}
     * ======================================================== */
    if (ikp_is_channel_topic(topic))
    {
        if (!ikp_get_last_topic_token(topic, channel_token, sizeof(channel_token)))
        {
            return false;
        }

        /* MVP: comandos simples 1/0/3 */
        if (!ikp_parse_simple_state(data, &state))
        {
            /* aquí caerán más adelante /CMD:10, /CMD:40, /CMD:50, etc. */
            return false;
        }

        /* Canal local decimal */
        if (ikp_parse_decimal_channel(channel_token, &channel))
        {
            return ikp_build_local_relay_msg(msg, channel, state);
        }

        /* Canal expansión (nmod-nrel) */
        if (ikp_parse_expansion_channel(channel_token, &module, &relay))
        {
            return ikp_build_exp_relay_msg(msg, module, relay, state);
        }

        return false;
    }

    /* ========================================================
     *  TOPIC RAÍZ: ikos/node/{imei}/cmd
     * ======================================================== */
        if (ikp_is_root_cmd_topic(topic))
    {
        uint8_t value;

        /* ----------------------------------------
         * Root simple commands
         * ---------------------------------------- */

        if (ikp_str_eq(data, "testchn"))
        {
            return ikp_build_root_cmd_no_payload(
                msg,
                IKP_OP_ACT,
                IKP_SYS_TEST_CHANNELS
            );
        }

        if (ikp_str_eq(data, "rst"))
        {
            return ikp_build_root_cmd_no_payload(
                msg,
                IKP_OP_ACT,
                IKP_SYS_RESET
            );
        }

        if (ikp_parse_key_u8(data, "em", 0U, 1U, &value))
        {
            return ikp_build_root_state_cmd(
                msg,
                IKP_SYS_METEO_ENABLE,
                value
            );
        }

        if (ikp_parse_key_u8(data, "nmod", 0U, 4U, &value))
        {
            return ikp_build_root_u8_cmd(
                msg,
                IKP_SYS_MODULES,
                value
            );
        }

        /* ----------------------------------------
         * Root /CMD:* commands
         * ---------------------------------------- */
        if (ikp_parse_cmd20_scan(data))
        {
            return ikp_build_root_cmd_no_payload(
                msg,
                IKP_OP_DISC,
                IKP_SYS_OPERATOR_SCAN
            );
        }

        {
            ikp_operator_select_t op_sel;

            if (ikp_parse_cmd20_select(data, &op_sel))
            {
                return ikp_build_root_operator_select_cmd(msg, &op_sel);
            }
        }

        {
            uint16_t tmqtt;

            if (ikp_parse_cmd30_tmqtt(data, &tmqtt))
            {
                return ikp_build_cfg_u16_cmd(
                    msg,
                    IKP_CFG_MQTT_PERIOD,
                    tmqtt
                );
            }
        }

        if (strncmp(data, "/CMD:", 5U) == 0)
        {
            return false;
        }

        /* Otros códigos legacy root aún no implementados:
         * 1201, 2011, 1191, telemetría, etc.
         */
        return false;
    }

    return false;
}

/* ============================================================
 *  UNIT TEST HELPERS
 * ============================================================ */

static uint32_t g_test_pass = 0;
static uint32_t g_test_fail = 0;

static void ikp_test_assert(bool condition, const char *test_name)
{
    if (condition)
    {
        g_test_pass++;
        printf("[PASS] %s\n", test_name);
    }
    else
    {
        g_test_fail++;
        printf("[FAIL] %s\n", test_name);
    }
}

static void ikp_test_begin_case(const char *case_name)
{
    printf("\n--- %s ---\n", case_name);
}

static void ikp_test_print_summary(void)
{
    printf("\n=== TEST SUMMARY ===\n");
    printf("PASS: %lu\n", (unsigned long)g_test_pass);
    printf("FAIL: %lu\n", (unsigned long)g_test_fail);
    printf("====================\n");
}

/* ============================================================
 *  TABLE-DRIVEN CASES
 * ============================================================ */

typedef struct
{
    const char *name;
    const char *topic;
    const char *payload;
    bool expect_ok;
    uint8_t expect_class;
    uint8_t expect_op;
    uint8_t expect_target;
    uint8_t expect_field;
    uint16_t expect_payload_len;
    uint8_t expect_payload0;
} ikp_test_case_t;

static void ikp_run_case(const ikp_test_case_t *tc)
{
    ikp_msg_t msg;
    bool ok;

    if (tc == NULL)
    {
        ikp_test_assert(false, "null_test_case");
        return;
    }

    ok = ikp_mqtt_legacy_parse(tc->topic, tc->payload, &msg);

    {
        char name_buf[96];

        snprintf(name_buf, sizeof(name_buf), "%s.parse_ok", tc->name);
        ikp_test_assert(ok == tc->expect_ok, name_buf);
    }

    if (!tc->expect_ok)
    {
        return;
    }

    {
        char name_buf[96];

        snprintf(name_buf, sizeof(name_buf), "%s.class", tc->name);
        ikp_test_assert(msg.obj_class == tc->expect_class, name_buf);

        snprintf(name_buf, sizeof(name_buf), "%s.op", tc->name);
        ikp_test_assert(msg.op == tc->expect_op, name_buf);

        snprintf(name_buf, sizeof(name_buf), "%s.target", tc->name);
        ikp_test_assert(msg.target == tc->expect_target, name_buf);

        snprintf(name_buf, sizeof(name_buf), "%s.field", tc->name);
        ikp_test_assert(msg.field == tc->expect_field, name_buf);

        snprintf(name_buf, sizeof(name_buf), "%s.payload_len", tc->name);
        ikp_test_assert(msg.payload_len == tc->expect_payload_len, name_buf);

        if (tc->expect_payload_len > 0U)
        {
            snprintf(name_buf, sizeof(name_buf), "%s.payload0", tc->name);
            ikp_test_assert(msg.payload[0] == tc->expect_payload0, name_buf);
        }
    }
}

/* ============================================================
 *  UNIT TESTS - CHANNEL TOPICS
 * ============================================================ */

static void unit_test_channel_local_valid_decimal_range_current_behavior(void)
{
    char topic[64];
    uint8_t channels[] = {0U, 1U, 2U, 3U, 4U, 5U, 10U, 255U};
    size_t i;

    ikp_test_begin_case("channel_local_valid_decimal_range_current_behavior");

    for (i = 0; i < (sizeof(channels) / sizeof(channels[0])); i++)
    {
        ikp_msg_t msg;
        bool ok;
        char label[96];

        snprintf(topic, sizeof(topic),
                 "ikos/node/123456/cmd/channel/%u",
                 (unsigned)channels[i]);

        ok = ikp_mqtt_legacy_parse(topic, "1", &msg);

        snprintf(label, sizeof(label), "local_decimal_%u.parse_ok", (unsigned)channels[i]);
        ikp_test_assert(ok, label);

        if (!ok)
        {
            continue;
        }

        snprintf(label, sizeof(label), "local_decimal_%u.class", (unsigned)channels[i]);
        ikp_test_assert(msg.obj_class == IKP_CLASS_RLY, label);

        snprintf(label, sizeof(label), "local_decimal_%u.op", (unsigned)channels[i]);
        ikp_test_assert(msg.op == IKP_OP_SET, label);

        snprintf(label, sizeof(label), "local_decimal_%u.target", (unsigned)channels[i]);
        ikp_test_assert(msg.target == channels[i], label);

        snprintf(label, sizeof(label), "local_decimal_%u.field", (unsigned)channels[i]);
        ikp_test_assert(msg.field == IKP_RLY_STATE, label);

        snprintf(label, sizeof(label), "local_decimal_%u.payload_len", (unsigned)channels[i]);
        ikp_test_assert(msg.payload_len == sizeof(ikp_set_state_u8_t), label);

        snprintf(label, sizeof(label), "local_decimal_%u.payload0", (unsigned)channels[i]);
        ikp_test_assert(msg.payload[0] == 1U, label);
    }
}

static void unit_test_channel_expansion_valid_current_behavior(void)
{
    ikp_test_case_t cases[] =
    {
        {
            .name = "exp_1_1_on",
            .topic = "ikos/node/123456/cmd/channel/(1-1)",
            .payload = "1",
            .expect_ok = true,
            .expect_class = IKP_CLASS_EXP_RLY,
            .expect_op = IKP_OP_SET,
            .expect_target = 1U,
            .expect_field = IKP_RLY_STATE,
            .expect_payload_len = sizeof(ikp_set_state_u8_t),
            .expect_payload0 = 1U
        },
        {
            .name = "exp_1_3_on",
            .topic = "ikos/node/123456/cmd/channel/(1-3)",
            .payload = "1",
            .expect_ok = true,
            .expect_class = IKP_CLASS_EXP_RLY,
            .expect_op = IKP_OP_SET,
            .expect_target = 3U,
            .expect_field = IKP_RLY_STATE,
            .expect_payload_len = sizeof(ikp_set_state_u8_t),
            .expect_payload0 = 1U
        },
        {
            .name = "exp_4_10_off",
            .topic = "ikos/node/123456/cmd/channel/(4-10)",
            .payload = "3",
            .expect_ok = true,
            .expect_class = IKP_CLASS_EXP_RLY,
            .expect_op = IKP_OP_SET,
            .expect_target = 10U,
            .expect_field = IKP_RLY_STATE,
            .expect_payload_len = sizeof(ikp_set_state_u8_t),
            .expect_payload0 = 0U
        }
    };

    size_t i;

    ikp_test_begin_case("channel_expansion_valid_current_behavior");

    for (i = 0; i < (sizeof(cases) / sizeof(cases[0])); i++)
    {
        ikp_run_case(&cases[i]);
    }
}

static void unit_test_channel_invalid_topics(void)
{
    const char *topics[] =
    {
        "ikos/node/123456/invalid/3",
        "ikos/node/123456/cmd/channel/",
        "ikos/node/123456/cmd/channel/a",
        "ikos/node/123456/cmd/channel/(a-b)",
        "ikos/node/123456/cmd/channel/(1-a)",
        "ikos/node/123456/cmd/channel/(-1)",
        "ikos/node/123456/cmd/channel/(0-1)",
        "ikos/node/123456/cmd/channel/(1-0)",
        "ikos/node/123456/cmd/channel/(1-256)",
        "ikos/node/123456/cmd/channel/(256-1)",
        "ikos/node/123456/cmd/channel/999999999999"
    };

    size_t i;

    ikp_test_begin_case("channel_invalid_topics");

    for (i = 0; i < (sizeof(topics) / sizeof(topics[0])); i++)
    {
        ikp_msg_t msg;
        bool ok;
        char label[96];

        ok = ikp_mqtt_legacy_parse(topics[i], "1", &msg);

        snprintf(label, sizeof(label), "invalid_topic_%u.rejected", (unsigned)i);
        ikp_test_assert(!ok, label);
    }
}

static void unit_test_channel_invalid_payloads(void)
{
    const char *payloads[] =
    {
        "0", "2", "4", "5", "7", "-1", "11",
        "", " ", "on", "off", "1 ", " 1", "3 ", " 3", "1\n", "3\n"
    };

    size_t i;

    ikp_test_begin_case("channel_invalid_payloads");

    for (i = 0; i < (sizeof(payloads) / sizeof(payloads[0])); i++)
    {
        ikp_msg_t msg;
        bool ok;
        char label[96];

        ok = ikp_mqtt_legacy_parse(
            "ikos/node/123456/cmd/channel/3",
            payloads[i],
            &msg
        );

        snprintf(label, sizeof(label), "invalid_payload_%u.rejected", (unsigned)i);
        ikp_test_assert(!ok, label);
    }
}

static void unit_test_channel_null_args(void)
{
    ikp_msg_t msg;

    ikp_test_begin_case("channel_null_args");

    ikp_test_assert(!ikp_mqtt_legacy_parse(NULL, "1", &msg), "null_topic_rejected");
    ikp_test_assert(!ikp_mqtt_legacy_parse("ikos/node/123456/cmd/channel/3", NULL, &msg), "null_data_rejected");
    ikp_test_assert(!ikp_mqtt_legacy_parse("ikos/node/123456/cmd/channel/3", "1", NULL), "null_msg_rejected");
}

/* ============================================================
 *  UNIT TESTS - ROOT TOPIC
 * ============================================================ */

static void unit_test_root_valid_commands(void)
{
    ikp_test_case_t cases[] =
    {
        {
            .name = "root_testchn",
            .topic = "ikos/node/123456/cmd",
            .payload = "testchn",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_ACT,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_TEST_CHANNELS,
            .expect_payload_len = 0U,
            .expect_payload0 = 0U
        },
        {
            .name = "root_rst",
            .topic = "ikos/node/123456/cmd",
            .payload = "rst",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_ACT,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_RESET,
            .expect_payload_len = 0U,
            .expect_payload0 = 0U
        },
        {
            .name = "root_em_0",
            .topic = "ikos/node/123456/cmd",
            .payload = "em=0",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_SET,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_METEO_ENABLE,
            .expect_payload_len = sizeof(ikp_set_state_u8_t),
            .expect_payload0 = 0U
        },
        {
            .name = "root_em_1",
            .topic = "ikos/node/123456/cmd",
            .payload = "em=1",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_SET,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_METEO_ENABLE,
            .expect_payload_len = sizeof(ikp_set_state_u8_t),
            .expect_payload0 = 1U
        },
        {
            .name = "root_nmod_0",
            .topic = "ikos/node/123456/cmd",
            .payload = "nmod=0",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_SET,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_MODULES,
            .expect_payload_len = sizeof(ikp_set_u8_t),
            .expect_payload0 = 0U
        },
        {
            .name = "root_nmod_4",
            .topic = "ikos/node/123456/cmd",
            .payload = "nmod=4",
            .expect_ok = true,
            .expect_class = IKP_CLASS_SYS,
            .expect_op = IKP_OP_SET,
            .expect_target = IKP_TARGET_SELF,
            .expect_field = IKP_SYS_MODULES,
            .expect_payload_len = sizeof(ikp_set_u8_t),
            .expect_payload0 = 4U
        }
    };

    size_t i;

    ikp_test_begin_case("root_valid_commands");

    for (i = 0; i < (sizeof(cases) / sizeof(cases[0])); i++)
    {
        ikp_run_case(&cases[i]);
    }
}

static void unit_test_root_invalid_commands(void)
{
    const char *payloads[] =
    {
        "testCHN",
        "RST",
        "em=2",
        "em=-1",
        "em=",
        "em=a",
        "em = 1",
        " em=1",
        "em=1 ",
        "nmod=5",
        "nmod=-1",
        "nmod=",
        "nmod=a",
        "nmod = 4",
        "nmod=4 ",
        "1201",
        "2011",
        "hola",
        ""
    };

    size_t i;

    ikp_test_begin_case("root_invalid_commands");

    for (i = 0; i < (sizeof(payloads) / sizeof(payloads[0])); i++)
    {
        ikp_msg_t msg;
        bool ok;
        char label[96];

        ok = ikp_mqtt_legacy_parse("ikos/node/123456/cmd", payloads[i], &msg);

        snprintf(label, sizeof(label), "root_invalid_%u.rejected", (unsigned)i);
        ikp_test_assert(!ok, label);
    }
}

static void unit_test_root_invalid_topics(void)
{
    const char *topics[] =
    {
        "ikos/node/123456/cmd/",
        "ikos/node/123456/cmd/test",
        "ikos/node/123456/CMD",
        "ikos/node//cmd",
        "badprefix/node/123456/cmd"
    };

    size_t i;

    ikp_test_begin_case("root_invalid_topics");

    for (i = 0; i < (sizeof(topics) / sizeof(topics[0])); i++)
    {
        ikp_msg_t msg;
        bool ok;
        char label[96];

        ok = ikp_mqtt_legacy_parse(topics[i], "testchn", &msg);

        snprintf(label, sizeof(label), "root_invalid_topic_%u.rejected", (unsigned)i);
        ikp_test_assert(!ok, label);
    }
}

static void unit_test_parse_root_cmd20_scan(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:20",
        &msg
    );

    ikp_test_assert(ok, "root_cmd20_scan_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_cmd20_scan_class");
    ikp_test_assert(msg.op == IKP_OP_DISC, "root_cmd20_scan_op");
    ikp_test_assert(msg.target == IKP_TARGET_SELF, "root_cmd20_scan_target");
    ikp_test_assert(msg.field == IKP_SYS_OPERATOR_SCAN, "root_cmd20_scan_field");
    ikp_test_assert(msg.payload_len == 0U, "root_cmd20_scan_no_payload");
}

static void unit_test_parse_root_cmd20_select(void)
{
    ikp_msg_t msg;
    ikp_operator_select_t *payload;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:20/R/&OP=21401&ID=7",
        &msg
    );

    ikp_test_assert(ok, "root_cmd20_select_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_cmd20_select_class");
    ikp_test_assert(msg.op == IKP_OP_SET, "root_cmd20_select_op");
    ikp_test_assert(msg.target == IKP_TARGET_SELF, "root_cmd20_select_target");
    ikp_test_assert(msg.field == IKP_SYS_OPERATOR_SELECT, "root_cmd20_select_field");
    ikp_test_assert(msg.payload_len == sizeof(ikp_operator_select_t), "root_cmd20_select_payload_len");

    payload = (ikp_operator_select_t *)msg.payload;
    ikp_test_assert(strcmp(payload->op, "21401") == 0, "root_cmd20_select_op_value");
    ikp_test_assert(strcmp(payload->id, "7") == 0, "root_cmd20_select_id_value");
}

static void unit_test_parse_root_cmd30_tmqtt(void)
{
    ikp_msg_t msg;
    ikp_set_u16_t *payload;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:30/&tmqtt=3600",
        &msg
    );

    ikp_test_assert(ok, "root_cmd30_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_CFG, "root_cmd30_class");
    ikp_test_assert(msg.op == IKP_OP_SET, "root_cmd30_op");
    ikp_test_assert(msg.target == IKP_TARGET_SELF, "root_cmd30_target");
    ikp_test_assert(msg.field == IKP_CFG_MQTT_PERIOD, "root_cmd30_field");
    ikp_test_assert(msg.payload_len == sizeof(ikp_set_u16_t), "root_cmd30_payload_len");

    payload = (ikp_set_u16_t *)msg.payload;
    ikp_test_assert(payload->value == 3600U, "root_cmd30_value");
}

static void unit_test_reject_root_cmd20_select_missing_op(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:20/R/&ID=7",
        &msg
    );

    ikp_test_assert(!ok, "root_cmd20_select_missing_op_rejected");
}

static void unit_test_reject_root_cmd20_select_missing_id(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:20/R/&OP=21401",
        &msg
    );

    ikp_test_assert(!ok, "root_cmd20_select_missing_id_rejected");
}

static void unit_test_reject_root_cmd30_invalid_range(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:30/&tmqtt=3601",
        &msg
    );

    ikp_test_assert(!ok, "root_cmd30_invalid_range_rejected");
}

static void unit_test_reject_root_cmd30_invalid_format(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:30/&tmqtt=",
        &msg
    );

    ikp_test_assert(!ok, "root_cmd30_invalid_format_rejected");
}

/* ============================================================
 *  PUBLIC TEST RUNNER
 * ============================================================ */

void ikp_mqtt_legacy_run_tests(void)
{
    g_test_pass = 0;
    g_test_fail = 0;

    printf("\n=== IKP MQTT LEGACY TESTS ===\n");

    /* Cobertura real del comportamiento actual */
    unit_test_channel_local_valid_decimal_range_current_behavior();
    unit_test_channel_expansion_valid_current_behavior();
    unit_test_channel_invalid_topics();
    unit_test_channel_invalid_payloads();
    unit_test_channel_null_args();

    unit_test_root_valid_commands();
    unit_test_root_invalid_commands();
    unit_test_root_invalid_topics();

    unit_test_parse_root_cmd20_scan();
    unit_test_parse_root_cmd20_select();
    unit_test_parse_root_cmd30_tmqtt();
    unit_test_reject_root_cmd20_select_missing_op();
    unit_test_reject_root_cmd20_select_missing_id();
    unit_test_reject_root_cmd30_invalid_range();
    unit_test_reject_root_cmd30_invalid_format();

    ikp_test_print_summary();
    if (g_test_fail > 0)
    {
        printf("\nTEST RESULT: FAIL ❌\n");
    }
    else
    {
        printf("\nTEST RESULT: PASS ✅\n");
    }
    printf("=== END TESTS ===\n\n");
}