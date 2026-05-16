/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_MQTT_CLIENT_H__
#define __ION_MQTT_CLIENT_H__

#include <ion/mqtt.h>

namespace ion::mqtt
{

/**
 * Lightweight MQTT networking client that connects to a broker server
 * and publishes/subscribes to messages. Supports MQTT 3.1.1 and SSL/TLS.
 */
class mqttClient
{
public:
    mqttClient();
    ~mqttClient();

    bool Connect( const mqtt_config& config );
    bool Disconnect();
   
    inline bool IsConnected() const             { return mConnected; }
    inline const mqtt_config& GetConfig() const { return mConfig; }
    
    bool Publish( string_view topic, string_view msg, uint8_t qos=0, bool retain=false );

    bool Subscribe( string_view topic );
    bool Unsubscribe( string_view topic );

    int Read( mqtt_message* msg, int timeout=MQTT_TIMEOUT );
    int Wait( uint8_t type, uint16_t id, int timeout=MQTT_TIMEOUT );

protected:
    bool initSSL();
    bool initSocket();

    int readPacket(int timeout=MQTT_TIMEOUT, mqtt_message* msg=NULL);
    int readPacket(uint8_t* buffer, uint32_t size);

    static int sendPacket(void* socket, const void* buffer, uint32_t size);
    static int sendPacketSSL(void* socket, const void* buffer, uint32_t size);

    mqtt_session mSession;
    mqtt_config  mConfig;

    bool     mConnected;
    uint8_t* mRxBuffer;
    int      mSocket;
    string   mURL;
    string   mIP;
    
    SSL*     mSSL;
    SSL_CTX* mSSLContext;
    X509*    mSSLCert;
};

} // namespace ion

#endif