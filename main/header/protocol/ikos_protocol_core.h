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

#define IKP_MAX_FRAME_SIZE    65535U                                    /* Límite teórico del frame de protocolo */
#define IKP_MAX_PAYLOAD_SIZE  1024U                                     /* Límite operativo de payload en este firmware */
#define IKP_CRC_SIZE          2U                                        /* Tamaño del CRC16 al final de la trama */
#define IKP_HEADER_SIZE       ((uint16_t)sizeof(ikp_header_t))          /* Tamaño de cabecera lógica: ver,len,ctrl,src,dst,seq,class,op,target,field */
#define IKP_MIN_FRAME_SIZE    (2U + IKP_HEADER_SIZE + IKP_CRC_SIZE)     /* Tamaño mínimo físico: SOF(2) + header(11) + CRC(2) */

#define IKP_TARGET_ALL        0x00                                      /* Target especial: todos los elementos de la clase */
#define IKP_TARGET_SELF       0xFF                                      /* Target especial: el propio dispositivo */

/* ============================================================
 *  BASIC ENUMS
 * ============================================================ */

 typedef enum                                        /* Direcciones posibles del protocolo */
{
    IKP_ADDR_NONE      = 0x00,                      /* Ninguna dirección */    
    IKP_ADDR_SERVER    = 0x01,                      /* Dirección del servidor MQTT */
    IKP_ADDR_CORE      = 0x02,                      /* Dirección del ESP32 principal */
    IKP_ADDR_DISPLAY   = 0x03,                      /* Dirección de la pantalla */
    IKP_ADDR_BROADCAST = 0xFF                       /* Dirección BROADCAST */
} ikp_addr_t;


typedef enum                                         /* Clases principales del protocolo */
{
    IKP_CLASS_NONE,                                 /* Clase no definida */
    IKP_CLASS_SYS,                                  /* Sistema principal */
    IKP_CLASS_PWR,                                  /* Potencia, batería y gauge */
    IKP_CLASS_SNS,                                  /* Sensores */
    IKP_CLASS_RLY,                                  /* Relés o salidas discretas */
    IKP_CLASS_EXP_RLY,                              /* Relés conectados a expansiones */
    IKP_CLASS_BUS,                                  /* Buses físicos */
    IKP_CLASS_DEV,                                  /* Dispositivos externos */
    IKP_CLASS_DSP,                                  /* Pantalla o display */
    IKP_CLASS_APP,                                  /* Aplicaciones o módulos lógicos */
    IKP_CLASS_CFG,                                  /* Configuración general */
    IKP_CLASS_FW,                                   /* Firmware */
    IKP_CLASS_CAP,                                  /* Capacidades soportadas */
    IKP_CLASS_DIAG                                  /* Diagnóstico */
} ikp_class_t;                                      /* Tipo de clases del protocolo */

typedef enum                                         /* Operaciones soportadas */
{
    IKP_OP_NONE = 0x00,                             /* Operación no definida */
    IKP_OP_GET  = 0x01,                             /* Lectura de datos */
    IKP_OP_SET  = 0x02,                             /* Escritura de datos */
    IKP_OP_ACT  = 0x03,                             /* Acción inmediata */
    IKP_OP_RUN  = 0x04,                             /* Ejecutar programa o secuencia */
    IKP_OP_STOP = 0x05,                             /* Parar proceso */
    IKP_OP_DISC = 0x06,                             /* Descubrimiento o búsqueda */
    IKP_OP_RSP  = 0x07,                             /* Respuesta */
    IKP_OP_EVT  = 0x08,                             /* Evento espontáneo */
    IKP_OP_TLM  = 0x09                              /* Telemetría periódica */
} ikp_op_t;                                         /* Tipo de operaciones */

/* ============================================================
 *  CONTROL FLAGS
 * ============================================================ */

typedef enum                                         /* Flags del campo CTRL */
{
    IKP_FLAG_ACK_REQ   = (1U << 0),                 /* El emisor requiere respuesta */
    IKP_FLAG_IS_RSP    = (1U << 1),                 /* La trama es una respuesta */
    IKP_FLAG_IS_EVT    = (1U << 2),                 /* La trama es un evento */
    IKP_FLAG_IS_ERR    = (1U << 3),                 /* La trama indica error */
    IKP_FLAG_BROADCAST = (1U << 4),                 /* La trama se emite en broadcast */
    IKP_FLAG_RESERVED5 = (1U << 5),                 /* Reservado para futuro */
    IKP_FLAG_RESERVED6 = (1U << 6),                 /* Reservado para futuro */
    IKP_FLAG_RESERVED7 = (1U << 7)                  /* Reservado para futuro */
} ikp_flag_t;                                       /* Tipo de flags de control */

/* ============================================================
 *  RESULT / ERROR CODES
 * ============================================================ */

typedef enum
{
    IKP_RES_OK              = 0x00,
    IKP_RES_UNKNOWN_CLASS   = 0x01,
    IKP_RES_UNKNOWN_FIELD   = 0x02,
    IKP_RES_INVALID_OP      = 0x03,
    IKP_RES_INVALID_TARGET  = 0x04,
    IKP_RES_INVALID_VALUE   = 0x05,
    IKP_RES_BUSY            = 0x06,
    IKP_RES_TIMEOUT         = 0x07,
    IKP_RES_CRC_FAIL        = 0x08,
    IKP_RES_HW_FAIL         = 0x09,
    IKP_RES_NOT_SUPPORTED   = 0x0A,
    IKP_RES_NOT_FOUND       = 0x0B,
    IKP_RES_FORBIDDEN       = 0x0C,
    IKP_RES_MALFORMED       = 0x0D,
    IKP_RES_OVERFLOW        = 0x0E,
    IKP_RES_NOT_IMPLEMENTED = 0x0F
} ikp_result_t;                                  /* Tipo de resultados */

/* ============================================================
 *  APP TYPES
 * ============================================================ */

typedef enum                                         /* Tipos de aplicaciones lógicas de alto nivel */
{
    IKP_APP_TYPE_NONE   = 0x00,                     /* Sin módulo lógico */
    IKP_APP_TYPE_MIST   = 0x01,                     /* Nebulización */
    IKP_APP_TYPE_SHADE  = 0x02,                     /* Sombreo */
    IKP_APP_TYPE_WINDOW = 0x03,                     /* Ventana */
    IKP_APP_TYPE_FERT   = 0x04,                     /* Fertirrigación */
    IKP_APP_TYPE_AGIT   = 0x05                      /* Agitación */
} ikp_app_type_t;                                   /* Tipo de módulo lógico */

/* ============================================================
 *  DEVICE TYPES
 * ============================================================ */

typedef enum                                         /* Tipos de dispositivos conocidos */
{
    IKP_DEV_TYPE_NONE        = 0x00,                /* Tipo no definido */
    IKP_DEV_TYPE_CONNECT     = 0x01,                /* Nodo principal CONNECT */
    IKP_DEV_TYPE_SENSOR      = 0x02,                /* Sensor genérico */
    IKP_DEV_TYPE_RLY_EXP     = 0x03,                /* Expansión de relés */
    IKP_DEV_TYPE_DISPLAY     = 0x04,                /* Pantalla CONNECT */
    IKP_DEV_TYPE_GAUGE       = 0x05,                /* Gauge de batería */
    IKP_DEV_TYPE_ECS10       = 0x06,                /* Sensor ECS10 */
    IKP_DEV_TYPE_METEO       = 0x07                 /* Sensor o estación meteo */
} ikp_device_type_t;                                /* Tipo de dispositivo */

/* ============================================================
 *  CORE STRUCTS
 * ============================================================ */

#pragma pack(push, 1)                               /* Eliminar padding interno */

/*
 * Frame físico:
 * [SOF1][SOF2][VER][LEN][CTRL][SRC][DST][SEQ][CLASS][OP][TARGET][FIELD][DATA...][CRC16]
 */
typedef struct                                      /* Cabecera lógica común del protocolo */
{
    uint8_t ver;                                    /* Versión del protocolo */
    uint16_t len;                                    /* Longitud interna desde CTRL hasta CRC16 inclusive */
    uint8_t ctrl;                                   /* Flags de control */
    uint8_t src;                                    /* Nodo origen */
    uint8_t dst;                                    /* Nodo destino */
    uint8_t seq;                                    /* Número de secuencia */
    uint8_t obj_class;                              /* Clase del objeto */
    uint8_t op;                                     /* Operación solicitada */
    uint8_t target;                                 /* Instancia objetivo */
    uint8_t field;                                  /* Campo o recurso objetivo */
} ikp_header_t;                                     /* Tipo de cabecera */

#pragma pack(pop)                                   /* Restaurar empaquetado normal */

/* ============================================================
 *  GENERIC FRAME VIEW
 * ============================================================ */

typedef struct                                      /* Vista en RAM de una trama parseada */
{
    ikp_header_t header;                            /* Cabecera interpretada */
    const uint8_t *payload;                         /* Puntero al payload variable */
    uint16_t payload_len;                            /* Longitud del payload */
} ikp_frame_view_t;                                 /* Tipo de vista de frame */

/* ============================================================
 *  HELPER MACROS
 * ============================================================ */

#define IKP_CTRL_HAS(_ctrl, _flag)   (((_ctrl) & (uint8_t)(_flag)) != 0U) /* Comprobar si un flag está activo */

#define IKP_MAKE_CTRL(_ack, _rsp, _evt, _err, _bc) \
    ( ((uint8_t)((_ack) ? IKP_FLAG_ACK_REQ   : 0U)) | /* Bit ACK requerido */ \
      ((uint8_t)((_rsp) ? IKP_FLAG_IS_RSP    : 0U)) | /* Bit respuesta */ \
      ((uint8_t)((_evt) ? IKP_FLAG_IS_EVT    : 0U)) | /* Bit evento */ \
      ((uint8_t)((_err) ? IKP_FLAG_IS_ERR    : 0U)) | /* Bit error */ \
      ((uint8_t)((_bc)  ? IKP_FLAG_BROADCAST : 0U)) ) /* Bit broadcast */

#define IKP_FRAME_TOTAL_SIZE(_payload_len) \
    ((uint16_t)(2U + sizeof(ikp_header_t) + (uint16_t)(_payload_len) + IKP_CRC_SIZE)) /* Tamaño físico total de la trama */

#define IKP_LEN_FIELD_VALUE(_payload_len) \
    ((uint16_t)(8U + (uint16_t)(_payload_len) + IKP_CRC_SIZE)) /* Valor del campo LEN: CTRL..FIELD + payload + CRC */

/* ============================================================
 *  OPTIONAL DEBUG STRING TABLES
 * ============================================================ */

static const char * const ikp_class_str[] =         /* Nombres legibles de clases */
{
    "NONE",                                         /* 0x00 */
    "SYS",                                          /* 0x01 */
    "PWR",                                          /* 0x02 */
    "SNS",                                          /* 0x03 */
    "RLY",                                          /* 0x04 */
    "BUS",                                          /* 0x05 */
    "DEV",                                          /* 0x06 */
    "DSP",                                          /* 0x07 */
    "APP",                                          /* 0x08 */
    "CFG",                                          /* 0x09 */
    "FW",                                           /* 0x0A */
    "CAP",                                          /* 0x0B */
    "DIAG"                                          /* 0x0C */
};

static const char * const ikp_op_str[] =            /* Nombres legibles de operaciones */
{
    "NONE",                                         /* 0x00 */
    "GET",                                          /* 0x01 */
    "SET",                                          /* 0x02 */
    "ACT",                                          /* 0x03 */
    "RUN",                                          /* 0x04 */
    "STOP",                                         /* 0x05 */
    "DISC",                                         /* 0x06 */
    "RSP",                                          /* 0x07 */
    "EVT",                                          /* 0x08 */
    "TLM"                                           /* 0x09 */
};

static const char * const ikp_result_str[] =        /* Nombres legibles de resultados */
{
    "OK",                                           /* 0x00 */
    "UNKNOWN_CLASS",                                /* 0x01 */
    "UNKNOWN_FIELD",                                /* 0x02 */
    "INVALID_OP",                                   /* 0x03 */
    "INVALID_TARGET",                               /* 0x04 */
    "INVALID_VALUE",                                /* 0x05 */
    "BUSY",                                         /* 0x06 */
    "TIMEOUT",                                      /* 0x07 */
    "CRC_FAIL",                                     /* 0x08 */
    "HW_FAIL",                                      /* 0x09 */
    "NOT_SUPPORTED",                                /* 0x0A */
    "NOT_FOUND",                                    /* 0x0B */
    "FORBIDDEN",                                    /* 0x0C */
    "MALFORMED",                                    /* 0x0D */
    "OVERFLOW"                                      /* 0x0E */
    "NOT_IMPLEMENTED"                               /* 0x0F */
};

#ifdef __cplusplus                                   /* Si se compila desde C++ */
}                                                   /* Cierre de extern "C" */
#endif                                               /* Fin condicional C++ */

#endif /* IKOS_PROTOCOL_CORE_H */                   /* Fin de la guarda de inclusión */