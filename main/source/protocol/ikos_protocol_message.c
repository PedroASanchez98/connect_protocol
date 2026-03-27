/**
 * @file ikos_protocol_message.c
 * @brief Utilidades básicas para construir y manejar mensajes internos IKP
 */

#include <string.h>

#include "ikos_protocol_message.h"

/* ============================================================
 *  PUBLIC API
 * ============================================================ */

/**
 * @brief Inicializa un mensaje IKP a estado limpio
 *
 * Pone todos los campos a cero y deja el mensaje en un
 * estado base consistente.
 *
 * @param msg Puntero al mensaje a inicializar
 */
void ikp_msg_init(ikp_msg_t *msg)
{
    if (msg == NULL)
    {
        return;
    }

    memset(msg, 0, sizeof(ikp_msg_t));
}

/**
 * @brief Construye un mensaje de comando base sin payload
 *
 * Inicializa el mensaje y rellena los campos mínimos para una
 * operación interna de tipo comando.
 *
 * El payload queda vacío y deberá completarse después, si aplica.
 *
 * @param msg    Mensaje a construir
 * @param src    Nodo origen
 * @param dst    Nodo destino
 * @param cls    Clase del objeto
 * @param op     Operación
 * @param target Instancia objetivo
 * @param field  Campo objetivo
 */
void ikp_msg_build_cmd(
    ikp_msg_t *msg,
    uint8_t src,
    uint8_t dst,
    ikp_class_t cls,
    ikp_op_t op,
    uint8_t target,
    uint8_t field)
{
    if (msg == NULL)
    {
        return;
    }

    ikp_msg_init(msg);

    msg->src      = src;
    msg->dst      = dst;
    msg->seq      = 0U;
    msg->ctrl     = IKP_MAKE_CTRL(true, false, false, false, false);
    msg->obj_class = cls;
    msg->op       = op;
    msg->target   = target;
    msg->field    = field;
    msg->payload_len = 0U;
}

/**
 * @brief Copia datos al payload interno del mensaje
 *
 * Copia un bloque de memoria dentro del buffer interno del mensaje.
 * Si la longitud excede el máximo permitido, la operación falla.
 *
 * @param msg  Mensaje destino
 * @param data Datos de entrada
 * @param len  Longitud en bytes
 *
 * @return true si la copia se realizó correctamente
 * @return false si los parámetros no son válidos o hay overflow
 */
bool ikp_msg_set_payload(ikp_msg_t *msg, const void *data, uint16_t len)
{
    if (msg == NULL || data == NULL)
    {
        return false;
    }

    if (len > IKP_MAX_PAYLOAD_SIZE)
    {
        return false;
    }

    memcpy(msg->payload, data, len);
    msg->payload_len = len;

    return true;
}