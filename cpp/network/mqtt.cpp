/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/mqtt.h>
#include <ion/json.h>
#include <ion/datetime.h>


namespace ion
{

// setDefaults
void mqtt_config::setDefaults()
{
    port = MQTT_TCP_PORT;
    timeout = MQTT_RX_TIMEOUT;
    keepAlive = MQTT_KEEP_ALIVE;
    maxMessageSize = MQTT_MAX_MESSAGE_SIZE;

    id = "ion_mqtt_" + ion::timefmt("%Y%m%d%H%M%S");
    ssl = false; 
    clean = false;      
}

// setDefaults
void mqtt_config::setDefaults(const mqtt_config& cfg)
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

// json
string mqtt_config::json(int indent) const
{
    return ion::json({
        {"host", host},
        {"port", port},
        {"id", id},
        {"username", username},
        {"password", password},
        {"ssl", ssl},
        {"clean", clean},
        {"timeout", timeout},
        {"keepAlive", keepAlive},
        {"maxMessageSize", maxMessageSize}
    }).dump(indent);
}

} // namespace ion

