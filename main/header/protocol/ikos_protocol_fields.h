#ifndef IKOS_PROTOCOL_FIELDS_H                       /* Guardia de inclusión del header de campos */
#define IKOS_PROTOCOL_FIELDS_H                       /* Marca de inclusión activa */

#ifdef __cplusplus                                   /* Si se compila desde C++ */
extern "C" {                                         /* Exportar con ABI C */
#endif                                               /* Fin condicional C++ */

/* ============================================================
 *  FIELDS BY CLASS
 * ============================================================ */

/* ---------- SYS ---------- */
typedef enum                                         /* Campos de la clase SYS */
{
    IKP_SYS_INFO            = 0x01,                 /* Información general del sistema */
    IKP_SYS_FW_VER          = 0x02,                 /* Versión de firmware */
    IKP_SYS_HW_VER          = 0x03,                 /* Versión de hardware */
    IKP_SYS_IMEI            = 0x04,                 /* IMEI o identificador único */
    IKP_SYS_MODULES         = 0x05,                 /* Módulos integrados detectados */
    IKP_SYS_STATUS          = 0x06,                 /* Estado general del sistema */
    IKP_SYS_UPTIME          = 0x07,                 /* Tiempo desde reinicio */
    IKP_SYS_RESET           = 0x08,                 /* Recurso asociado a reset */
    IKP_SYS_TEST_CHANNELS   = 0x09,                 /* testchn */
    IKP_SYS_METEO_ENABLE    = 0x0A,                 /* em=0 / em=1 */
    IKP_SYS_OPERATOR_SCAN   = 0x0B,                 /* Escaneo de operadores móviles */
    IKP_SYS_OPERATOR_SELECT = 0x0C                  /* Selección de operador móvil */
} ikp_sys_field_t;                                  /* Tipo de campos SYS */

/* ---------- PWR ---------- */
typedef enum                                         /* Campos de la clase PWR */
{
    IKP_PWR_BAT_VOLT    = 0x01,                     /* Voltaje de batería */
    IKP_PWR_BAT_LEVEL   = 0x02,                     /* Nivel o porcentaje de batería */
    IKP_PWR_BAT_CURRENT = 0x03,                     /* Corriente de batería */
    IKP_PWR_GAUGE_CFG   = 0x04,                     /* Configuración del gauge */
    IKP_PWR_LOW_THR     = 0x05,                     /* Umbral de batería baja */
    IKP_PWR_CRIT_THR    = 0x06,                     /* Umbral de batería crítica */
    IKP_PWR_STATUS      = 0x07                      /* Estado energético general */
} ikp_pwr_field_t;                                  /* Tipo de campos PWR */

/* ---------- SNS ---------- */
typedef enum                                         /* Campos de la clase SNS */
{
    IKP_SNS_VALUE   = 0x01,                         /* Lectura actual del sensor */
    IKP_SNS_STATUS  = 0x02,                         /* Estado del sensor */
    IKP_SNS_ADDR    = 0x03,                         /* Dirección actual del sensor */
    IKP_SNS_CFG     = 0x04,                         /* Configuración del sensor */
    IKP_SNS_TYPE    = 0x05,                         /* Tipo de sensor */
    IKP_SNS_PERIOD  = 0x06,                         /* Período de lectura */
    IKP_SNS_CAL     = 0x07,                         /* Calibración */
    IKP_SNS_SCAN    = 0x08                          /* Descubrimiento de sensores */
} ikp_sns_field_t;                                  /* Tipo de campos SNS */

/* ---------- RLY ---------- */
typedef enum                                         /* Campos de la clase RLY */
{
    IKP_RLY_STATE    = 0x01,                        /* Estado de un relé */
    IKP_RLY_MASK     = 0x02,                        /* Estado agregado en máscara */
    IKP_RLY_SAFE_CFG = 0x03,                        /* Configuración de seguridad */
    IKP_RLY_PULSE    = 0x04,                        /* Pulso temporizado */
    IKP_RLY_ALL_OFF  = 0x05                         /* Apagado global */
} ikp_rly_field_t;                                  /* Tipo de campos RLY */

/* ---------- BUS ---------- */
typedef enum                                         /* Campos de la clase BUS */
{
    IKP_BUS_RS485_CFG    = 0x01,                    /* Configuración del RS485 */
    IKP_BUS_RS485_STATUS = 0x02,                    /* Estado del RS485 */
    IKP_BUS_RS485_SCAN   = 0x03,                    /* Escaneo del RS485 */
    IKP_BUS_I2C_CFG      = 0x04,                    /* Configuración del I2C */
    IKP_BUS_UART_CFG     = 0x05,                    /* Configuración del UART */
    IKP_BUS_SPI_CFG      = 0x06                     /* Configuración del SPI */
} ikp_bus_field_t;                                  /* Tipo de campos BUS */

/* ---------- DEV ---------- */
typedef enum                                         /* Campos de la clase DEV */
{
    IKP_DEV_INFO      = 0x01,                       /* Información del dispositivo */
    IKP_DEV_ADDR      = 0x02,                       /* Dirección del dispositivo */
    IKP_DEV_STATUS    = 0x03,                       /* Estado del dispositivo */
    IKP_DEV_CFG       = 0x04,                       /* Configuración del dispositivo */
    IKP_DEV_REG_READ  = 0x05,                       /* Lectura de registro */
    IKP_DEV_REG_WRITE = 0x06,                       /* Escritura de registro */
    IKP_DEV_RESET     = 0x07,                       /* Reset del dispositivo */
    IKP_DEV_DISCOVER  = 0x08                        /* Descubrimiento de dispositivos */
} ikp_dev_field_t;                                  /* Tipo de campos DEV */

/* ---------- DSP ---------- */
typedef enum                                         /* Campos de la clase DSP */
{
    IKP_DSP_INFO    = 0x01,                         /* Información de pantalla */
    IKP_DSP_STATUS  = 0x02,                         /* Estado de pantalla */
    IKP_DSP_CFG     = 0x03,                         /* Configuración de pantalla */
    IKP_DSP_SCREEN  = 0x04,                         /* Contenido de pantalla */
    IKP_DSP_TIMEOUT = 0x05                          /* Timeout de pantalla */
} ikp_dsp_field_t;                                  /* Tipo de campos DSP */

/* ---------- APP ---------- */
typedef enum                                         /* Campos de la clase APP */
{
    IKP_APP_PROGRAM = 0x01,                         /* Programa o receta */
    IKP_APP_STATUS  = 0x02,                         /* Estado de ejecución */
    IKP_APP_PARAM   = 0x03,                         /* Parámetros de aplicación */
    IKP_APP_RESULT  = 0x04                          /* Resultado o finalización */
} ikp_app_field_t;                                  /* Tipo de campos APP */

/* ---------- CAP ---------- */
typedef enum                                         /* Campos de la clase CAP */
{
    IKP_CAP_INFO    = 0x01,                         /* Resumen de capacidades */
    IKP_CAP_CLASSES = 0x02,                         /* Clases soportadas */
    IKP_CAP_FIELDS  = 0x03,                         /* Campos soportados */
    IKP_CAP_ACTIONS = 0x04                          /* Acciones soportadas */
} ikp_cap_field_t;                                  /* Tipo de campos CAP */

/* ---------- CFG ---------- */
typedef enum
{
    IKP_CFG_MQTT_PERIOD = 0x01
} ikp_cfg_field_t;

static inline const char *ikp_sys_field_name(uint8_t field)
{
    switch ((ikp_sys_field_t)field)
    {
        case IKP_SYS_INFO:            return "IKP_SYS_INFO";
        case IKP_SYS_FW_VER:          return "IKP_SYS_FW_VER";
        case IKP_SYS_HW_VER:          return "IKP_SYS_HW_VER";
        case IKP_SYS_IMEI:            return "IKP_SYS_IMEI";
        case IKP_SYS_MODULES:         return "IKP_SYS_MODULES";
        case IKP_SYS_STATUS:          return "IKP_SYS_STATUS";
        case IKP_SYS_UPTIME:          return "IKP_SYS_UPTIME";
        case IKP_SYS_RESET:           return "IKP_SYS_RESET";
        case IKP_SYS_TEST_CHANNELS:   return "IKP_SYS_TEST_CHANNELS";
        case IKP_SYS_METEO_ENABLE:    return "IKP_SYS_METEO_ENABLE";
        case IKP_SYS_OPERATOR_SCAN:   return "IKP_SYS_OPERATOR_SCAN";
        case IKP_SYS_OPERATOR_SELECT: return "IKP_SYS_OPERATOR_SELECT";
        default:                      return "IKP_SYS_FIELD_UNKNOWN";
    }
}

static inline const char *ikp_rly_field_name(uint8_t field)
{
    switch ((ikp_rly_field_t)field)
    {
        case IKP_RLY_STATE: return "IKP_RLY_STATE";
        default:            return "IKP_RLY_FIELD_UNKNOWN";
    }
}

static inline const char *ikp_cfg_field_name(uint8_t field)
{
    switch ((ikp_cfg_field_t)field)
    {
        case IKP_CFG_MQTT_PERIOD: return "IKP_CFG_MQTT_PERIOD";
        default:                  return "IKP_CFG_FIELD_UNKNOWN";
    }
}

static inline const char *ikp_field_name(uint8_t obj_class, uint8_t field)
{
    switch ((ikp_class_t)obj_class)
    {
        case IKP_CLASS_SYS:
            return ikp_sys_field_name(field);

        case IKP_CLASS_RLY:
        case IKP_CLASS_EXP_RLY:
            return ikp_rly_field_name(field);

        case IKP_CLASS_CFG:
            return ikp_cfg_field_name(field);

        default:
            return "IKP_FIELD_UNKNOWN";
    }
}

#ifdef __cplusplus                                   /* Si se compila desde C++ */
}                                                   /* Cierre de extern "C" */
#endif                                               /* Fin condicional C++ */

#endif /* IKOS_PROTOCOL_FIELDS_H */                 /* Fin de la guarda de inclusión */