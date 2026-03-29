#ifndef IKOS_PROTOCOL_PAYLOADS_H                     /* Guardia de inclusión del header de payloads */
#define IKOS_PROTOCOL_PAYLOADS_H                     /* Marca de inclusión activa */

#ifdef __cplusplus                                   /* Si se compila desde C++ */
extern "C" {                                         /* Exportar con ABI C */
#endif                                               /* Fin condicional C++ */

#include <stdint.h>                                  /* Tipos enteros fijos */

/* ============================================================
 *  COMMON PAYLOAD STRUCTS
 * ============================================================ */

#pragma pack(push, 1)                               /* Forzar empaquetado compacto */

typedef struct
{
    uint8_t value;
} ikp_set_u8_t;

typedef struct
{
    uint16_t value;
} ikp_set_u16_t;

typedef struct
{
    char op[16];
    char id[16];
} ikp_operator_select_t;

/* Resultado mínimo en respuestas */
typedef struct                                      /* Payload de respuesta simple */
{
    uint8_t result;                                 /* Código de resultado */
} ikp_rsp_result_t;                                 /* Tipo de respuesta mínima */

/* Respuesta con valor uint8 */
typedef struct                                      /* Payload de respuesta con valor de 8 bits */
{
    uint8_t result;                                 /* Código de resultado */
    uint8_t value;                                  /* Valor devuelto */
} ikp_rsp_u8_t;                                     /* Tipo de respuesta uint8 */

/* Respuesta con valor uint16 */
typedef struct                                      /* Payload de respuesta con valor de 16 bits */
{
    uint8_t  result;                                /* Código de resultado */
    uint16_t value;                                 /* Valor devuelto */
} ikp_rsp_u16_t;                                    /* Tipo de respuesta uint16 */

/* Escritura de dirección simple */
typedef struct                                      /* Payload para cambio de dirección */
{
    uint8_t addr;                                   /* Nueva dirección */
} ikp_set_addr_u8_t;                                /* Tipo de payload de dirección */

/* Estado simple ON/OFF */
typedef struct                                      /* Payload para fijar un estado simple */
{
    uint8_t state;                                  /* Estado deseado */
} ikp_set_state_u8_t;                               /* Tipo de payload de estado */

/* Acción sobre relé o subcanal */
typedef struct                                      /* Payload para actuar sobre un canal concreto */
{
    uint8_t channel;                                /* Canal o relé objetivo */
    uint8_t value;                                  /* Valor a aplicar al canal */
} ikp_dev_channel_state_t;                          /* Tipo de payload canal/valor */

/* Pulso simple */
typedef struct                                      /* Payload para pulso temporizado */
{
    uint8_t  channel;                               /* Canal objetivo */
    uint16_t time_ms;                               /* Tiempo del pulso en ms */
} ikp_dev_pulse_t;                                  /* Tipo de payload de pulso */

/* Lectura/escritura de registro genérico */
typedef struct                                      /* Payload para acceso a registros genéricos */
{
    uint16_t reg;                                   /* Registro objetivo */
    uint16_t value;                                 /* Valor asociado al registro */
} ikp_dev_reg_u16_t;                                /* Tipo de payload de registro */

/* Parámetros básicos RS485 */
typedef struct                                      /* Payload de configuración del bus RS485 */
{
    uint32_t baudrate;                              /* Velocidad en baudios */
    uint8_t  parity;                                /* Paridad configurada */
    uint8_t  stop_bits;                             /* Número de bits de parada */
    uint16_t timeout_ms;                            /* Timeout de comunicación */
} ikp_rs485_cfg_t;                                  /* Tipo de configuración RS485 */

/* Config genérica de sensor */
typedef struct                                      /* Payload de configuración básica de sensor */
{
    uint16_t period_ms;                             /* Período de muestreo */
    uint8_t  flags;                                 /* Flags de configuración */
} ikp_sensor_cfg_t;                                 /* Tipo de configuración de sensor */

/* Config básica del gauge */
typedef struct                                      /* Payload de configuración del gauge */
{
    uint16_t low_thr_mv;                            /* Umbral de batería baja en mV */
    uint16_t crit_thr_mv;                           /* Umbral de batería crítica en mV */
    uint16_t design_cap_mah;                        /* Capacidad nominal de diseño en mAh */
    uint8_t  flags;                                 /* Flags de configuración */
} ikp_gauge_cfg_t;                                  /* Tipo de configuración del gauge */


#pragma pack(pop)                                   /* Restaurar empaquetado normal */

#ifdef __cplusplus                                   /* Si se compila desde C++ */
}                                                   /* Cierre de extern "C" */
#endif                                               /* Fin condicional C++ */

#endif /* IKOS_PROTOCOL_PAYLOADS_H */               /* Fin de la guarda de inclusión */