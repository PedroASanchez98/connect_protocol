#ifndef IKOS_PROTOCOL_MESSAGE_H
#define IKOS_PROTOCOL_MESSAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "ikos_protocol_core.h"

/* ============================================================
 *  INTERNAL MESSAGE LIMITS
 * ============================================================ */

/*
 * Límite operativo de payload soportado por este firmware.
 * No coincide necesariamente con el límite teórico del frame
 * del protocolo binario.
 */
#define IKP_MAX_PAYLOAD_SIZE    1024U

/* ============================================================
 *  INTERNAL MESSAGE STRUCTURE
 * ============================================================ */

/*
 * Representación interna en RAM de un mensaje IKP.
 *
 * Esta estructura no representa directamente el frame físico
 * serializado del protocolo binario, sino el mensaje lógico
 * que se intercambia entre:
 *
 *   - traductor MQTT legado
 *   - dispatcher
 *   - handlers
 *   - drivers
 *
 * El frame físico (SOF, LEN, CRC...) se resolverá en la capa
 * de codificación/decodificación binaria cuando corresponda.
 */
typedef struct
{
    uint8_t src;                                   /* Nodo origen */
    uint8_t dst;                                   /* Nodo destino */
    uint8_t seq;                                   /* Número de secuencia */
    uint8_t ctrl;                                  /* Flags de control */

    ikp_class_t obj_class;                         /* Clase del objeto */
    ikp_op_t    op;                                /* Operación solicitada */
    uint8_t     target;                            /* Instancia objetivo */
    uint8_t     field;                             /* Campo objetivo */

    uint8_t  payload[IKP_MAX_PAYLOAD_SIZE];        /* Payload interno */
    uint16_t payload_len;                          /* Longitud válida del payload */
} ikp_msg_t;

/* ============================================================
 *  PUBLIC API
 * ============================================================ */

/*
 * Inicializa un mensaje IKP a estado limpio.
 */
void ikp_msg_init(ikp_msg_t *msg);

/*
 * Construye un mensaje de comando base sin payload.
 */
void ikp_msg_build_cmd(
    ikp_msg_t *msg,
    uint8_t src,
    uint8_t dst,
    ikp_class_t cls,
    ikp_op_t op,
    uint8_t target,
    uint8_t field
);

/*
 * Copia datos al payload interno del mensaje.
 *
 * Devuelve false si la longitud excede IKP_MAX_PAYLOAD_SIZE
 * o si los parámetros no son válidos.
 */
bool ikp_msg_set_payload(ikp_msg_t *msg, const void *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* IKOS_PROTOCOL_MESSAGE_H */