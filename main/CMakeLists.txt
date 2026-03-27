idf_component_register(
    SRCS "app_main.c"
    "source/mqtt/ikos_protocol_mqtt_legacy.c"
    "source/protocol/ikos_protocol_message.c"

    INCLUDE_DIRS "."
    "header/protocol"
    "header/mqtt"
    )
