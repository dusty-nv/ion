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
bool mqtt_message::parse(uint8_t* buf, uint32_t packet_length, uint32_t rlen, uint8_t rlb)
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
        // message topic string
        // fixed header length = 1 for "flags" byte + rlb for length bytes
		uint16_t len = uint16_t(buf[rlb+1])<<8;	// MSB of topic UTF
		len |= buf[rlb+2];	                    // LSB of topic UTF
        
		// start of topic = add 1 for "flags", rlb for remaining length, 2 for UTF
		uint8_t* topic_buf = buf + rlb + 3;

        // payload pointer + size
        uint16_t offset = len + rlb + 3; // fixed header + topic size

		if( qos != 0 )
			offset += 2;  // add two bytes of msg id

        // offset is now pointing to start of payload
		data = buf + offset;
				
		// length of the message is remaining length - variable header
		// variable header is: offset - fixed header
		// fixed header is: 1 + rlb
		// so, lom = remlen - (offset - (1+rlb))
      	size = rlen - (offset-(rlb+1));

        if( len > 16 ) {
            LogWarning("Unusual topic length=%hu in MQTT message (rlb=%hhu rlen=%u pkt=%u size=%u)", len, rlb, rlen, packet_length, size);
            return false;
        }

        const uint32_t exp = packet_length - offset /*- rlb - 1*/;

        if( size != exp ) {
            LogWarning("MQTT message had unexpected payload length (%u vs %u)", size, exp);
            return false;
        }

        // move the topic string to the beginning of the buffer so we can add NULL-termination
        // as the payload follows directly after the topic, and the header is done being used
        for( uint16_t n=0; n < len; n++ )
            buf[n] = topic_buf[n];

        topic = (char*)buf;

        topic[len] = '\0';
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

