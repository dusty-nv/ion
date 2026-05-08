/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/mqtt_session.h>
#include <ion/mqtt.h>

#include <ion/json.h>
#include <ion/logging.h>


namespace ion
{

// parse
bool mqtt_message::parse(uint8_t* buffer, size_t length)
{
    type = MQTTParseMessageType(buffer);
    qos = MQTTParseMessageQos(buffer);
    id = mqtt_parse_msg_id(buffer);

    if( type == MQTT_MSG_PUBLISH )
    {
        size = mqtt_parse_pub_msg_ptr(buffer, (const uint8_t**)&data);
        const uint16_t topic_len = mqtt_parse_pub_topic_ptr(buffer, (const uint8_t**)&topic);
        
        // move the topic string to the beginning of the buffer so we can add NULL-termination
        // as the payload follows directly after the topic, and the header is done being used
        for( uint16_t n=0; n < topic_len; n++ )
            buffer[n] = topic[n];

        topic = (char*)buffer;

        topic[topic_len] = '\0';
        data[size] = '\0';
    }
    else
    {
        size = 0;
        data = NULL;
        topic = NULL;
    }

    return true;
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

