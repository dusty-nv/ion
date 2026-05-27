/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_MQTT_HPP__
#define __ION_MQTT_HPP__

#include <ion/mqtt.h>
#include <ion/datetime.h>


// forward declarations
typedef struct mqtt_session_t* mqtt_session;

typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;
typedef struct x509_st X509;


namespace ion {
    
using namespace ion::mqtt;

// minimum_size
inline uint8_t mqtt_message::minimum_size(uint8_t type)
{
    switch(type)
    {
        case MQTT_PUBLISH:
        case MQTT_SUBACK:
        case MQTT_SUBSCRIBE:      
        case MQTT_UNSUBSCRIBE:  
        case MQTT_CONNECT:      return 5;
        case MQTT_PUBACK:
        case MQTT_PUBREC:
        case MQTT_PUBREL:
        case MQTT_PUBCOMP:
        case MQTT_CONNACK:
        case MQTT_UNSUBACK:     return 4;
        case MQTT_PINGREQ:
        case MQTT_PINGRESP:
        case MQTT_DISCONNECT:   return 2;
        default:                return 0;
    }
}

// type_str
inline const char* mqtt_message::type_str(uint8_t type)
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

// type_str
inline const char* mqtt_message::type_str() const {
    return type_str(type);
}

// parse_type
inline uint8_t mqtt_message::parse_type(uint8_t* data) {
    return *data & 0xF0;
}

// defaults
inline mqtt_config mqtt_config::defaults() 
{
    mqtt_config cfg;
    cfg.setDefaults();
    return cfg;
}

// setDefaults
inline void mqtt_config::setDefaults()
{
    port = MQTT_TCP_PORT;
    timeout = MQTT_RX_TIMEOUT;
    keepAlive = MQTT_KEEP_ALIVE;
    maxMessageSize = MQTT_MAX_SIZE;

    id = "ion_mqtt_" + ion::timefmt("%Y%m%d%H%M%S");
    ssl = false; 
    clean = false;      
}

// setDefaults
inline void mqtt_config::setDefaults(const mqtt_config& cfg)
{
    setDefaults();

    host = cfg.host;
    ssl = cfg.ssl;
    clean = cfg.clean;
    username = cfg.username;
    password = cfg.password;

    if( !cfg.id.empty() )
        id = cfg.id;

    if( cfg.port != 0 )
        port = cfg.port;

    if( cfg.timeout != 0 )
        timeout = cfg.timeout;

    if( cfg.keepAlive != 0 )
        keepAlive = cfg.keepAlive;

    if( cfg.maxMessageSize != 0 )
        maxMessageSize = cfg.maxMessageSize;
}

} // namespace ion

#endif