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
bool mqtt_message::parse(uint8_t* buf, size_t length, uint16_t remlen, uint8_t rlb)
{
    type = MQTTParseMessageType(buf);
    qos = MQTTParseMessageQos(buf);
    id = 0;

    // parse message id
    if( type >= MQTT_MSG_PUBLISH && type <= MQTT_MSG_UNSUBACK ) 
    {
		if(type == MQTT_MSG_PUBLISH) {
			if(qos != 0) {
				// fixed header length + Topic (UTF encoded)
				// = 1 for "flags" byte + rlb for length bytes + topic size
				uint8_t offset = *(buf+1+rlb)<<8;	// topic UTF MSB
				offset |= *(buf+1+rlb+1);			// topic UTF LSB
				offset += (1+rlb+2);					// fixed header + topic size
				id = *(buf+offset)<<8;				// id MSB
				id |= *(buf+offset+1);				// id LSB
			}
		} else {
			// fixed header length
			// 1 for "flags" byte + rlb for length bytes
			id = *(buf+1+rlb)<<8;	// id MSB
			id |= *(buf+1+rlb+1);	// id LSB
		}
	}

    if( type == MQTT_MSG_PUBLISH )
    {
        // payload pointer + size
        uint8_t offset = (*(buf+1+rlb))<<8;	// topic UTF MSB
		offset |= *(buf+1+rlb+1);			// topic UTF LSB
		offset += (1+rlb+2);				// fixed header + topic size

		if( qos != 0 ) {
			offset += 2;					// add two bytes of msg id
		}

		data = (buf + offset);
				
		// offset is now pointing to start of message
		// length of the message is remaining length - variable header
		// variable header is offset - fixed header
		// fixed header is 1 + rlb
		// so, lom = remlen - (offset - (1+rlb))
      	size = remlen - (offset-(rlb+1));

        // message topic string
        // fixed header length = 1 for "flags" byte + rlb for length bytes
		uint16_t len = *(buf+1+rlb)<<8;	// MSB of topic UTF
		len |= *(buf+1+rlb+1);	        // LSB of topic UTF
        
		// start of topic = add 1 for "flags", rlb for remaining length, 2 for UTF
		uint8_t* topic_buf = (buf + (1+rlb+2));

        // move the topic string to the beginning of the buffer so we can add NULL-termination
        // as the payload follows directly after the topic, and the header is done being used
        for( uint16_t n=0; n < len; n++ )
            buf[n] = topic_buf[n];

        topic = (char*)buf;

        topic[len] = '\0';
        data[size] = '\0';

        if( len > 10 ) {
            LogWarning("Unusual topic length=%hu in MQTT message:  %s", len, topic);
        }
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

