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

    value = strtol(data, &endptr, 10);

    /* Debe ser un número puro */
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
         * Root /CMD:* reserved for next iteration
         * ---------------------------------------- */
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

static void ikp_test_assert(bool condition, const char *test_name)
{
    if (condition)
    {
        printf("[PASS] %s\n", test_name);
    }
    else
    {
        printf("[FAIL] %s\n", test_name);
    }
}

/* ============================================================
 *  UNIT TESTS - MQTT LEGACY PARSER
 * ============================================================ */

static void unit_test_parse_simple_on(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "1",
        &msg
    );

    ikp_test_assert(ok, "simple_on_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_RLY, "simple_on_class");
    ikp_test_assert(msg.target == 3, "simple_on_target");
    ikp_test_assert(msg.payload[0] == 1, "simple_on_state");
}

static void unit_test_parse_simple_off(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "3",
        &msg
    );

    ikp_test_assert(ok, "simple_off_parse_ok");
    ikp_test_assert(msg.payload[0] == 0, "simple_off_state");
}

static void unit_test_parse_expansion(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/(1-3)",
        "1",
        &msg
    );

    ikp_test_assert(ok, "exp_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_EXP_RLY, "exp_class");
    ikp_test_assert(msg.target == 3, "exp_target");
}

static void unit_test_parse_invalid_payload(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "7",
        &msg
    );

    ikp_test_assert(!ok, "invalid_payload_rejected");
}

static void unit_test_parse_invalid_topic(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/invalid/3",
        "1",
        &msg
    );

    ikp_test_assert(!ok, "invalid_topic_rejected");
}

static void unit_test_reject_zero(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "0",
        &msg
    );

    ikp_test_assert(!ok, "reject_0_payload");
}

static void unit_test_reject_2(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "2",
        &msg
    );

    ikp_test_assert(!ok, "reject_2_payload");
}

static void unit_test_reject_4(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd/channel/3",
        "4",
        &msg
    );

    ikp_test_assert(!ok, "reject_4_payload");
}

static void unit_test_parse_root_testchn(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "testchn",
        &msg
    );

    ikp_test_assert(ok, "root_testchn_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_testchn_class");
    ikp_test_assert(msg.op == IKP_OP_ACT, "root_testchn_op");
    ikp_test_assert(msg.target == IKP_TARGET_SELF, "root_testchn_target");
    ikp_test_assert(msg.field == IKP_SYS_TEST_CHANNELS, "root_testchn_field");
    ikp_test_assert(msg.payload_len == 0U, "root_testchn_no_payload");
}

static void unit_test_parse_root_rst(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "rst",
        &msg
    );

    ikp_test_assert(ok, "root_rst_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_rst_class");
    ikp_test_assert(msg.op == IKP_OP_ACT, "root_rst_op");
    ikp_test_assert(msg.target == IKP_TARGET_SELF, "root_rst_target");
    ikp_test_assert(msg.field == IKP_SYS_RESET, "root_rst_field");
    ikp_test_assert(msg.payload_len == 0U, "root_rst_no_payload");
}

static void unit_test_parse_root_em_on(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "em=1",
        &msg
    );

    ikp_test_assert(ok, "root_em_on_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_em_on_class");
    ikp_test_assert(msg.op == IKP_OP_SET, "root_em_on_op");
    ikp_test_assert(msg.field == IKP_SYS_METEO_ENABLE, "root_em_on_field");
    ikp_test_assert(msg.payload_len == sizeof(ikp_set_state_u8_t), "root_em_on_payload_len");
    ikp_test_assert(msg.payload[0] == 1U, "root_em_on_value");
}

static void unit_test_parse_root_em_off(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "em=0",
        &msg
    );

    ikp_test_assert(ok, "root_em_off_parse_ok");
    ikp_test_assert(msg.field == IKP_SYS_METEO_ENABLE, "root_em_off_field");
    ikp_test_assert(msg.payload[0] == 0U, "root_em_off_value");
}

static void unit_test_parse_root_nmod(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "nmod=4",
        &msg
    );

    ikp_test_assert(ok, "root_nmod_parse_ok");
    ikp_test_assert(msg.obj_class == IKP_CLASS_SYS, "root_nmod_class");
    ikp_test_assert(msg.op == IKP_OP_SET, "root_nmod_op");
    ikp_test_assert(msg.field == IKP_SYS_MODULES, "root_nmod_field");
    ikp_test_assert(msg.payload_len == sizeof(ikp_set_u8_t), "root_nmod_payload_len");
    ikp_test_assert(msg.payload[0] == 4U, "root_nmod_value");
}

static void unit_test_reject_root_em_invalid(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "em=2",
        &msg
    );

    ikp_test_assert(!ok, "root_em_invalid_rejected");
}

static void unit_test_reject_root_nmod_invalid(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "nmod=5",
        &msg
    );

    ikp_test_assert(!ok, "root_nmod_invalid_rejected");
}

static void unit_test_reject_root_cmd20_for_now(void)
{
    ikp_msg_t msg;

    bool ok = ikp_mqtt_legacy_parse(
        "ikos/node/123456/cmd",
        "/CMD:20",
        &msg
    );

    ikp_test_assert(!ok, "root_cmd20_reserved_rejected");
}
/* ============================================================
 *  PUBLIC TEST RUNNER
 * ============================================================ */

void ikp_mqtt_legacy_run_tests(void)
{
    printf("\n=== IKP MQTT LEGACY TESTS ===\n");

    unit_test_parse_simple_on();
    unit_test_parse_simple_off();
    unit_test_parse_expansion();
    unit_test_parse_invalid_payload();
    unit_test_parse_invalid_topic();

    unit_test_reject_zero();
    unit_test_reject_2();
    unit_test_reject_4();

    unit_test_parse_root_testchn();
    unit_test_parse_root_rst();
    unit_test_parse_root_em_on();
    unit_test_parse_root_em_off();
    unit_test_parse_root_nmod();
    unit_test_reject_root_em_invalid();
    unit_test_reject_root_nmod_invalid();
    unit_test_reject_root_cmd20_for_now();

    printf("=== END TESTS ===\n\n");
}
