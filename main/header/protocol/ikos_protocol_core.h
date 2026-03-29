#ifndef IKOS_PROTOCOL_CORE_H                         /* Guardia de inclusión del núcleo del protocolo */
#define IKOS_PROTOCOL_CORE_H                         /* Marca de inclusión activa */

#ifdef __cplusplus                                   /* Si se compila desde C++ */
extern "C" {                                         /* Exportar con ABI C */
#endif                                               /* Fin condicional C++ */

#include <stdint.h>                                  /* Tipos enteros fijos */
#include <stdbool.h>                                 /* Tipo bool */

/* ============================================================
 *  PROTOCOL VERSION / FRAME CONSTANTS
 * ============================================================ */

#define IKP_SOF1              0xAA                                      /* Primer byte de inicio de trama */
#define IKP_SOF2              0x55                                      /* Segundo byte de inicio de trama */
#define IKP_VERSION           0x01                                      /* Versión actual del protocolo */

#define IKP_MAX_FRAME_SIZE    65535U                                    /* Límite teórico absoluto del frame */
#define IKP_MAX_PAYLOAD_SIZE  1024U                                     /* Límite operativo de payload en este firmware */
#define IKP_CRC_SIZE          2U                                        /* Tamaño del CRC16 al final de la trama */
#define IKP_HEADER_SIZE       ((uint16_t)sizeof(ikp_header_t))          /* Tamaño de la cabecera lógica */
#define IKP_MIN_FRAME_SIZE    (2U + IKP_HEADER_SIZE + IKP_CRC_SIZE)     /* Tamaño mínimo físico: SOF + header + CRC */

#define IKP_TARGET_ALL        0x00                                      /* Target especial: todos los elementos de la clase */
#define IKP_TARGET_SELF       0xFF                                      /* Target especial: el propio dispositivo */

/* ============================================================
 *  PROTOCOL IDENTIFIERS
 * ============================================================ */

typedef enum
{
    IKP_ADDR_NONE      = 0x00,                                          /* Dirección no definida */
    IKP_ADDR_SERVER    = 0x01,                                          /* Servidor o backend */
    IKP_ADDR_CORE      = 0x02,                                          /* PCB principal / nodo local */
    IKP_ADDR_DISPLAY   = 0x03,                                          /* Nodo pantalla */
    IKP_ADDR_BLE_PEER  = 0x04,                                          /* Peer o nodo remoto enlazado por BLE */
    IKP_ADDR_BROADCAST = 0xFF                                           /* Broadcast a todos los nodos */
} ikp_addr_t;                                                           /* Direcciones del protocolo */

typedef enum
{
    IKP_CLASS_NONE = 0x00,                                              /* Clase no definida */
    IKP_CLASS_SYS  = 0x01,                                              /* Recursos propios de la PCB principal */
    IKP_CLASS_DEV  = 0x02,                                              /* Dispositivos o extensiones externas */
    IKP_CLASS_APP  = 0x03                                               /* Lógica compuesta de alto nivel */
} ikp_class_t;                                                          /* Clases principales del protocolo */

typedef enum
{
    IKP_OP_NONE = 0x00,                                                 /* Operación no definida */
    IKP_OP_GET  = 0x01,                                                 /* Lectura de datos */
    IKP_OP_SET  = 0x02,                                                 /* Escritura de datos */
    IKP_OP_ACT  = 0x03,                                                 /* Acción inmediata */
    IKP_OP_RUN  = 0x04,                                                 /* Ejecutar programa, secuencia o proceso */
    IKP_OP_STOP = 0x05,                                                 /* Parar proceso o ejecución */
    IKP_OP_DISC = 0x06,                                                 /* Descubrimiento o búsqueda */
    IKP_OP_RSP  = 0x07,                                                 /* Respuesta a una solicitud */
    IKP_OP_EVT  = 0x08,                                                 /* Evento espontáneo */
    IKP_OP_TLM  = 0x09                                                  /* Telemetría periódica */
} ikp_op_t;                                                             /* Operaciones del protocolo */

/* ============================================================
 *  CONTROL FLAGS
 * ============================================================ */

typedef enum
{
    IKP_FLAG_ACK_REQ   = (1U << 0),                                     /* El emisor requiere respuesta */
    IKP_FLAG_IS_RSP    = (1U << 1),                                     /* La trama es una respuesta */
    IKP_FLAG_IS_EVT    = (1U << 2),                                     /* La trama representa un evento */
    IKP_FLAG_IS_ERR    = (1U << 3),                                     /* La trama indica condición de error */
    IKP_FLAG_BROADCAST = (1U << 4),                                     /* La trama se emite en broadcast */
    IKP_FLAG_RESERVED5 = (1U << 5),                                     /* Reservado para futuro */
    IKP_FLAG_RESERVED6 = (1U << 6),                                     /* Reservado para futuro */
    IKP_FLAG_RESERVED7 = (1U << 7)                                      /* Reservado para futuro */
} ikp_flag_t;                                                           /* Flags del campo CTRL */

/* ============================================================
 *  RESULT / ERROR CODES
 * ============================================================ */

typedef enum
{
    IKP_RES_OK              = 0x00,                                     /* Operación correcta */
    IKP_RES_UNKNOWN_CLASS   = 0x01,                                     /* Clase desconocida */
    IKP_RES_UNKNOWN_FIELD   = 0x02,                                     /* Campo no soportado o desconocido */
    IKP_RES_INVALID_OP      = 0x03,                                     /* Operación no válida para esa clase/campo */
    IKP_RES_INVALID_TARGET  = 0x04,                                     /* Target no válido */
    IKP_RES_INVALID_VALUE   = 0x05,                                     /* Payload o valor inválido */
    IKP_RES_BUSY            = 0x06,                                     /* Recurso ocupado */
    IKP_RES_TIMEOUT         = 0x07,                                     /* Timeout en operación */
    IKP_RES_CRC_FAIL        = 0x08,                                     /* Error de CRC */
    IKP_RES_HW_FAIL         = 0x09,                                     /* Error de hardware */
    IKP_RES_NOT_SUPPORTED   = 0x0A,                                     /* Función no soportada */
    IKP_RES_NOT_FOUND       = 0x0B,                                     /* Recurso no encontrado */
    IKP_RES_FORBIDDEN       = 0x0C,                                     /* Operación prohibida */
    IKP_RES_MALFORMED       = 0x0D,                                     /* Trama o contenido mal formado */
    IKP_RES_OVERFLOW        = 0x0E,                                     /* Overflow o exceso de tamaño */
    IKP_RES_NOT_IMPLEMENTED = 0x0F                                      /* Funcionalidad aún no implementada */
} ikp_result_t;                                                         /* Resultados del protocolo */

/* ============================================================
 *  APP TYPES
 * ============================================================ */

typedef enum
{
    IKP_APP_TYPE_NONE   = 0x00,                                         /* Sin aplicación lógica asociada */
    IKP_APP_TYPE_IRRIG  = 0x01,                                         /* Riego */
    IKP_APP_TYPE_SHADE  = 0x02,                                         /* Sombreo */
    IKP_APP_TYPE_WINDOW = 0x03,                                         /* Ventanas o aperturas */
    IKP_APP_TYPE_FERT   = 0x04,                                         /* Fertirrigación / abonado */
    IKP_APP_TYPE_AGIT   = 0x05,                                         /* Agitación */
    IKP_APP_TYPE_MIST   = 0x06                                          /* Nebulización */
} ikp_app_type_t;                                                       /* Tipos de aplicación lógica */

/* ============================================================
 *  DEVICE TYPES
 * ============================================================ */

typedef enum
{
    IKP_DEV_TYPE_NONE       = 0x00,                                     /* Tipo no definido */
    IKP_DEV_TYPE_GENERIC    = 0x01,                                     /* Dispositivo externo genérico */
    IKP_DEV_TYPE_RELAY_EXP  = 0x02,                                     /* Expansión de relés */
    IKP_DEV_TYPE_SENSOR     = 0x03,                                     /* Sensor genérico */
    IKP_DEV_TYPE_METEO      = 0x04,                                     /* Estación o sensor meteo */
    IKP_DEV_TYPE_ECS10      = 0x05,                                     /* Dispositivo ECS10 */
    IKP_DEV_TYPE_RS485_NODE = 0x06                                      /* Nodo o esclavo RS485 */
} ikp_device_type_t;                                                    /* Tipos de dispositivo externo */

/* ============================================================
 *  CORE STRUCTS
 * ============================================================ */

#pragma pack(push, 1)                                                   /* Eliminar padding interno */

/*
 * Frame físico:
 * [SOF1][SOF2][VER][LEN][CTRL][SRC][DST][SEQ][CLASS][OP][TARGET][FIELD][DATA...][CRC16]
 */
typedef struct
{
    uint8_t ver;                                                        /* Versión del protocolo */
    uint16_t len;                                                       /* Longitud interna desde CTRL hasta CRC16 inclusive */
    uint8_t ctrl;                                                       /* Flags de control */
    uint8_t src;                                                        /* Nodo origen */
    uint8_t dst;                                                        /* Nodo destino */
    uint8_t seq;                                                        /* Número de secuencia */
    uint8_t obj_class;                                                  /* Clase del objeto */
    uint8_t op;                                                         /* Operación solicitada */
    uint8_t target;                                                     /* Instancia objetivo */
    uint8_t field;                                                      /* Campo o recurso objetivo */
} ikp_header_t;                                                         /* Cabecera lógica común */

#pragma pack(pop)                                                       /* Restaurar empaquetado normal */

/* ============================================================
 *  GENERIC FRAME VIEW
 * ============================================================ */

typedef struct
{
    ikp_header_t header;                                                /* Cabecera interpretada */
    const uint8_t *payload;                                             /* Puntero al payload variable */
    uint16_t payload_len;                                               /* Longitud del payload */
} ikp_frame_view_t;                                                     /* Vista en RAM de una trama parseada */

/* ============================================================
 *  HELPER MACROS
 * ============================================================ */

#define IKP_CTRL_HAS(_ctrl, _flag)   (((_ctrl) & (uint8_t)(_flag)) != 0U) /* Comprobar si un flag está activo */

#define IKP_MAKE_CTRL(_ack, _rsp, _evt, _err, _bc) \
    ( ((uint8_t)((_ack) ? IKP_FLAG_ACK_REQ   : 0U)) |                    /* Bit ACK requerido */ \
      ((uint8_t)((_rsp) ? IKP_FLAG_IS_RSP    : 0U)) |                    /* Bit respuesta */ \
      ((uint8_t)((_evt) ? IKP_FLAG_IS_EVT    : 0U)) |                    /* Bit evento */ \
      ((uint8_t)((_err) ? IKP_FLAG_IS_ERR    : 0U)) |                    /* Bit error */ \
      ((uint8_t)((_bc)  ? IKP_FLAG_BROADCAST : 0U)) )                    /* Bit broadcast */

#define IKP_FRAME_TOTAL_SIZE(_payload_len) \
    ((uint16_t)(2U + sizeof(ikp_header_t) + (uint16_t)(_payload_len) + IKP_CRC_SIZE)) /* Tamaño físico total de la trama */

#define IKP_LEN_FIELD_VALUE(_payload_len) \
    ((uint16_t)(8U + (uint16_t)(_payload_len) + IKP_CRC_SIZE))           /* Valor del campo LEN: CTRL..FIELD + payload + CRC */

/* ============================================================
 *  DEBUG STRING HELPERS
 * ============================================================ */

static inline const char *ikp_class_name(uint8_t cls)
{
    switch ((ikp_class_t)cls)
    {
        case IKP_CLASS_NONE: return "IKP_CLASS_NONE";
        case IKP_CLASS_SYS:  return "IKP_CLASS_SYS";
        case IKP_CLASS_DEV:  return "IKP_CLASS_DEV";
        case IKP_CLASS_APP:  return "IKP_CLASS_APP";
        default:             return "IKP_CLASS_UNKNOWN";
    }
}

static inline const char *ikp_op_name(uint8_t op)
{
    switch ((ikp_op_t)op)
    {
        case IKP_OP_NONE: return "IKP_OP_NONE";
        case IKP_OP_GET:  return "IKP_OP_GET";
        case IKP_OP_SET:  return "IKP_OP_SET";
        case IKP_OP_ACT:  return "IKP_OP_ACT";
        case IKP_OP_RUN:  return "IKP_OP_RUN";
        case IKP_OP_STOP: return "IKP_OP_STOP";
        case IKP_OP_DISC: return "IKP_OP_DISC";
        case IKP_OP_RSP:  return "IKP_OP_RSP";
        case IKP_OP_EVT:  return "IKP_OP_EVT";
        case IKP_OP_TLM:  return "IKP_OP_TLM";
        default:          return "IKP_OP_UNKNOWN";
    }
}

static inline const char *ikp_result_name(uint8_t res)
{
    switch ((ikp_result_t)res)
    {
        case IKP_RES_OK:              return "IKP_RES_OK";
        case IKP_RES_UNKNOWN_CLASS:   return "IKP_RES_UNKNOWN_CLASS";
        case IKP_RES_UNKNOWN_FIELD:   return "IKP_RES_UNKNOWN_FIELD";
        case IKP_RES_INVALID_OP:      return "IKP_RES_INVALID_OP";
        case IKP_RES_INVALID_TARGET:  return "IKP_RES_INVALID_TARGET";
        case IKP_RES_INVALID_VALUE:   return "IKP_RES_INVALID_VALUE";
        case IKP_RES_BUSY:            return "IKP_RES_BUSY";
        case IKP_RES_TIMEOUT:         return "IKP_RES_TIMEOUT";
        case IKP_RES_CRC_FAIL:        return "IKP_RES_CRC_FAIL";
        case IKP_RES_HW_FAIL:         return "IKP_RES_HW_FAIL";
        case IKP_RES_NOT_SUPPORTED:   return "IKP_RES_NOT_SUPPORTED";
        case IKP_RES_NOT_FOUND:       return "IKP_RES_NOT_FOUND";
        case IKP_RES_FORBIDDEN:       return "IKP_RES_FORBIDDEN";
        case IKP_RES_MALFORMED:       return "IKP_RES_MALFORMED";
        case IKP_RES_OVERFLOW:        return "IKP_RES_OVERFLOW";
        case IKP_RES_NOT_IMPLEMENTED: return "IKP_RES_NOT_IMPLEMENTED";
        default:                      return "IKP_RES_UNKNOWN";
    }
}

#ifdef __cplusplus                                   /* Si se compila desde C++ */
}                                                   /* Cierre de extern "C" */
#endif                                               /* Fin condicional C++ */

#endif /* IKOS_PROTOCOL_CORE_H */                   /* Fin de la guarda de inclusión */