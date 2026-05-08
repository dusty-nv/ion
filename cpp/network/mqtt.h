/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_MQTT_H__
#define __ION_MQTT_H__

#include <ion/config.h>


namespace ion
{

/**
 * MQTT status / error codes
 */
enum mqtt_status
{
    MQTT_OK = 1,                    /**< Request completed successfully */
    MQTT_EOF = 0,                   /**< Disconnected or no data read */
    MQTT_ERROR = -1,                /**< An I/O error occurred */
    MQTT_TIMEOUT = -2,              /**< The operation timed out */
};

/**
 * MQTT configuration defaults
 */
enum mqtt_defaults
{
    MQTT_TCP_PORT = 1883,           /**< MQTT default port (TCP) */
    MQTT_SSL_PORT = 8883,           /**< MQTT default port (SSL) */
    MQTT_RX_TIMEOUT = 10,           /**< MQTT default timeout (in seconds) */
    MQTT_KEEP_ALIVE = 30,           /**< MQTT default ping interval (in seconds) */
    MQTT_MAX_MESSAGE_SIZE = 1500    /**< MQTT default max message size */
};

/**
 * MQTT connection configuration options
 */
struct mqtt_config
{
    string   host;
    uint16_t port;
    string   id;
    string   username;
    string   password;
    bool     ssl;
    bool     clean;
    uint16_t timeout;
    uint16_t keepAlive;
    uint32_t maxMessageSize;

    void setDefaults();
    void setDefaults(const mqtt_config& config);

    static inline mqtt_config defaults();
    string json(int indent=0) const;
};

/**
 * MQTT message structure
 */
struct mqtt_message
{
    uint8_t  type;
    uint8_t  qos;
    uint16_t id;
    char*    topic;
    uint8_t* data;
    uint16_t size;

    inline const char* type_string() const;
    static inline const char* type_string(uint8_t type);
};

/**
 * MQTT message types
 */
enum mqtt_message_type
{
    MQTT_CONNECT     = 1<<4,
    MQTT_CONNACK     = 2<<4,
    MQTT_PUBLISH     = 3<<4,
    MQTT_PUBACK      = 4<<4,
    MQTT_PUBREC      = 5<<4,
    MQTT_PUBREL      = 6<<4,
    MQTT_PUBCOMP     = 7<<4,
    MQTT_SUBSCRIBE   = 8<<4,
    MQTT_SUBACK      = 9<<4,
    MQTT_UNSUBSCRIBE = 10<<4,
    MQTT_UNSUBACK    = 11<<4,
    MQTT_PINGREQ     = 12<<4,
    MQTT_PINGRESP    = 13<<4,
    MQTT_DISCONNECT  = 14<<4
};

// inline implementations
inline const char* mqtt_message::type_string(uint8_t type)
{
    switch(type)
    {
        case MQTT_CONNECT:      return "CONNECT";
        case MQTT_CONNACK:      return "CONNACK";
        case MQTT_PUBLISH:      return "PUBLISH";
        case MQTT_PUBACK:	    return "PUBACK";
        case MQTT_PUBREC:       return "PUBREC";
        case MQTT_PUBREL:       return "PUBREL";
        case MQTT_PUBCOMP:      return "PUBCOMP";
        case MQTT_SUBSCRIBE:    return "SUBSCRIBE";
        case MQTT_SUBACK:       return "SUBACK";
        case MQTT_UNSUBSCRIBE:  return "UNSUBSCRIBE";
        case MQTT_UNSUBACK:     return "UNSUBACK";
        case MQTT_PINGREQ:      return "PINGREQ";
        case MQTT_PINGRESP:     return "PINGRESP";
        case MQTT_DISCONNECT:   return "DISCONNECT";
        default:			    return "UNKNOWN";
    }
}

inline const char* mqtt_message::type_string() const {
    return type_string(type);
}

inline mqtt_config mqtt_config::defaults() 
{
    mqtt_config cfg;
    cfg.setDefaults();
    return cfg;
}

} // namespace ion

// forward declarations
typedef struct mqtt_session_t* mqtt_session;

typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;
typedef struct x509_st X509;

#include <ion/mqtt_client.h>

#endif