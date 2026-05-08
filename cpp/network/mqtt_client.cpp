/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/mqtt_client.h>
#include <ion/mqtt_session.h>

#include <ion/logging.h>

#include <openssl/bio.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>

#include <arpa/inet.h>
#include <linux/tcp.h>
#include <unistd.h>
#include <netdb.h>


namespace ion
{

// Constructor
mqttClient::mqttClient()
{
    mConnected = false;
    mRxBuffer = NULL;
    mSession = NULL;
    mSocket = -1;
    
    mSSL = NULL;
    mSSLCert = NULL;
    mSSLContext = NULL;
}

// Destructor
mqttClient::~mqttClient()
{
    Disconnect();

    if( mRxBuffer != NULL )
    {
        free(mRxBuffer);
        mRxBuffer = NULL;
    }
}

// Disconnect
bool mqttClient::Disconnect()
{
    if( mConnected )
    {
        mqtt_disconnect(mSession);
        mConnected = false;
    }

    if( mSSL )
    {
        SSL_free(mSSL);
        mSSL = NULL;
    }

    if( mSSLCert )
    {
        X509_free(mSSLCert);
        mSSLCert = NULL;
    }
    
    if( mSSLContext )
    {
        SSL_CTX_free(mSSLContext);
        mSSLContext = NULL;
    }

    if( mSocket >= 0 )
    {
        close(mSocket);
        mSocket = -1;
    }

    if( mSession )
    {
        delete mSession;
        mSession = NULL;
    }
    
    return true;
}

// Connect
bool mqttClient::Connect( const mqtt_config& config )
{
    mConfig.setDefaults(config);
    mURL = mConfig.host + ":" + std::to_string(mConfig.port);
    LogInfo("Connecting to MQTT server %s\n\nmqtt_config = %s\n", mURL.c_str(), mConfig.json(4).c_str());

    // create MQTT session
    mSession = new mqtt_session_t();

    if( !mSession )
    {
        LogError("Failed to create MQTT session");
        return false;
    }

    mqtt_init(mSession, mConfig.id.c_str());
    
    if( !mConfig.username.empty() || !mConfig.password.empty() )
        mqtt_init_auth(mSession, mConfig.username.c_str(), mConfig.password.c_str());

    // allocate receive buffers
    mRxBuffer = (uint8_t*)malloc(mConfig.maxMessageSize);

    if( !mRxBuffer )
    {
        LogError("MQTT failed to allocate %u bytes for RX buffer", mConfig.maxMessageSize);
        return false;
    }

    // open socket
    if( !initSocket() )
    {
        LogError("Failed to open %s connection to %s", mConfig.ssl ? "SSL" : "TCP", mURL.c_str());
        return false;
    }
    
    // send CONNECT message
    const int res = mqtt_connect(mSession);

    if( res <= 0 )
    {
        LogError("Failed to send MQTT CONNECT message to %s (error %i)", mURL.c_str(), res);
        return false;
    }

    // wait for CONNACK reply
    const int msg_len = readPacket(mConfig.timeout);

    if( msg_len < 0 )
    {
        LogWarning("MQTT network timeout waiting for CONNACK from %s", mURL.c_str());
        return false;
    }

    const uint8_t msg_type = MQTTParseMessageType(mRxBuffer);

    if( msg_type != MQTT_MSG_CONNACK )
    {
        LogError("MQTT received CONNACK from %s (received %s message)", mURL.c_str(), mqtt_message::type_string(msg_type));
        return false;
    }

    if( mRxBuffer[3] != 0x00 )
	{
		LogError("MQTT received invalid CONNACK message from %s", mURL.c_str());
		return false;
	}

    LogSuccess("MQTT connected over %s to %s (%s)", mConfig.ssl ? "SSL" : "TCP", mURL.c_str(), mIP.c_str());
    mConnected = true;
    return true;
}

// initSocket
bool mqttClient::initSocket()
{
    // first try resolving the hostname
    struct hostent* host = gethostbyname(mConfig.host.c_str());

    if( !host ) 
    {
        LogError("Could not resolve hostname %s", mConfig.host.c_str());
        return false;
    }

	// create the socket
	if( (mSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0 )
    {
        LogError("Failed to create socket");
		return false;
    }

	// disable Nagle Algorithm
    int flag = 1;

	if( setsockopt(mSocket, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag)) < 0 )
    {
        LogError("Failed to setsockopt(TCP_NODELAY)");
		return false;
    }

    // populate host address
	struct sockaddr_in socket_addr;

	socket_addr.sin_family = AF_INET;
	socket_addr.sin_port = htons(mConfig.port);
	socket_addr.sin_addr.s_addr = *(long*)(host->h_addr); //inet_addr(hostname);

    mIP = inet_ntoa(socket_addr.sin_addr);
    LogVerbose("Connecting over %s to %s (%s)", mConfig.ssl ? "SSL" : "TCP", mURL.c_str(), mIP.c_str());

	// connect the socket
	if( connect(mSocket, (struct sockaddr*)&socket_addr, sizeof(socket_addr)) < 0 ) 
    {
        LogError("Failed to connect socket to %s (%s)\n", mURL.c_str(), mIP.c_str());
        return false;
    }
    
    // initialize SSL if needed
    if( mConfig.ssl && !initSSL() )
        return false;

    // bind socket to MQTT
    mqtt_set_alive(mSession, mConfig.keepAlive);

	mSession->socket_info = mConfig.ssl ? (void*)mSSL : (void*)&mSocket;
	mSession->send = mConfig.ssl ? sendPacketSSL : sendPacket;

	return true;
}

// https://github.com/angstyloop/c-web/blob/main/openssl-fetch-example.c
// https://github.com/eclipse-paho/paho.mqtt.c/blob/master/src/SSLSocket.c
// https://stackoverflow.com/a/16328115

bool mqttClient::initSSL()
{
    // load OpenSSL library
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
    SSL_load_error_strings();

    if( SSL_library_init() < 0 )
    {
        LogError("Failed to initialize the OpenSSL library");
        return false;
    }

    // create new SSL context
    mSSLContext = SSL_CTX_new(TLS_method());

    if( !mSSLContext )
    {
        LogError("Failed to create SSL context");
        return false;
    }

    // enable default system CA paths
    if( SSL_CTX_set_default_verify_paths(mSSLContext) != 1 ) 
    {
        LogError("Failed to enable SSL default certificates path");
        return false;
    }

    SSL_CTX_set_verify(mSSLContext, SSL_VERIFY_PEER, NULL);

    // create new SSL session
    mSSL = SSL_new(mSSLContext);

    if( !mSSL )
    {
        LogError("Failed to create SSL session");
        return false;
    }

    // attach SSL session to the socket file descriptor
    if( SSL_set_fd(mSSL, mSocket) < 1 )
    {
        LogError("Failed to attach SSL session to socket");
        return false;
    }

    // connect to the server over SSL
    if( SSL_connect(mSSL) < 1 ) 
    {
        LogError("SSL error connecting to %s (%s)", mURL.c_str(), ERR_reason_error_string(ERR_get_error()));
        return false;
    }

    // Save the server's TLS certificate.
    mSSLCert = SSL_get_peer_certificate(mSSL);

    if( !mSSLCert ) 
    {
        LogError("Failed to get SSL peer certificate from %s", mURL.c_str());
        return false;
    }

    // Get certificate name
    X509_NAME* cert_name = X509_get_subject_name(mSSLCert);
    LogVerbose("Validated SSL certificate from: %s", X509_NAME_oneline(cert_name, NULL, 0));

    return true;
}

// Read
int mqttClient::Read( mqtt_message* msg, int timeout )
{
    uint8_t* buffer = NULL;
    const int result = readPacket(timeout, &buffer);

    if( result <= 0 )
        return result;

    msg->type = MQTTParseMessageType(buffer);
    msg->qos = MQTTParseMessageQos(buffer);
    msg->id = mqtt_parse_msg_id(buffer);

    if( msg->type == MQTT_MSG_PUBLISH )
    {
        msg->size = mqtt_parse_pub_msg_ptr(buffer, (const uint8_t**)&msg->data);
        const uint16_t topic_len = mqtt_parse_pub_topic_ptr(buffer, (const uint8_t**)&msg->topic);
        msg->topic[topic_len] = '\0';
    }
    else
    {
        msg->size = 0;
        msg->data = NULL;
        msg->topic = NULL;
    }

    return 1;
}

// readPacket
int mqttClient::readPacket( int timeout, uint8_t** buffer )
{
	if( timeout > 0 )
	{
		fd_set fds;
		struct timeval tmv;

		// Initialize the file descriptor set
		FD_ZERO(&fds);
		FD_SET(mSocket, &fds);

		// Initialize the timeout data structure
		tmv.tv_sec = timeout;
		tmv.tv_usec = 0;

		// select returns 0 if timeout, 1 if input available, -1 if error
        const int res = select(1, &fds, NULL, NULL, &tmv);

        if( res < 0 ) {
            LogError("Failure in select() on socket %s (errno %i - %s)", mURL.c_str(), errno, strerror(errno));
            return MQTT_ERROR;
        }
        else if( res ) {
            LogWarning("MQTT select() timeout during read (%i)", res);
            return MQTT_TIMEOUT;
        }
		/*else if( res == 0 ) {
			return -2; // timeout
        }*/
	}

	int total_bytes = 0, bytes_rcvd = 0;
	//memset(packet_buffer, 0, sizeof(packet_buffer));
	
    if( (bytes_rcvd = readPacket(mRxBuffer, mConfig.maxMessageSize)) <= 0 )
        return bytes_rcvd;

	total_bytes += bytes_rcvd; // keep tally of total bytes
    
	if( total_bytes < 2 )
    {
        LogError("Malformed short packet read from %s (%i bytes)", mURL.c_str(), total_bytes);
		return MQTT_ERROR;
    }

	// total length = remaining length + byte 1 of fixed header + remaining length part of fixed header
	const uint32_t packet_length = mqtt_parse_rem_len(mRxBuffer) + mqtt_num_rem_len_bytes(mRxBuffer) + 1;

	while( total_bytes < packet_length )
	{
        if( (bytes_rcvd = readPacket(mRxBuffer + total_bytes, mConfig.maxMessageSize)) <= 0 )
            return bytes_rcvd;

		total_bytes += bytes_rcvd;
	}

    if( buffer != NULL )
        *buffer = mRxBuffer;

	return packet_length;
}

// readPacket
inline int mqttClient::readPacket(uint8_t* buffer, uint32_t size)
{
    if( mConfig.ssl )
    {
        const int res = SSL_read(mSSL, buffer, size);

        if( res < 0 )
        {
            LogError("Failed read operation with SSL socket %s (%s)", mURL.c_str(), ERR_reason_error_string(ERR_get_error()));
            return MQTT_ERROR;
        }
        else if( res == 0 )
        {
            LogError("No data read from SSL socket %s (EOF - disconnected)", mURL.c_str());
            return MQTT_EOF;
        }

        return res;
    }
    else
    {
        const int res = recv(mSocket, buffer, size, 0);

        if( res < 0 ) 
        {
            LogError("Failed read operation with TCP socket %s (errno %i - %s)", mURL.c_str(), errno, strerror(errno));
            return MQTT_ERROR;
        }
        else if( res == 0 )
        {
            LogError("No data read from TCP socket %s (EOF - disconnected)", mURL.c_str());
            return MQTT_EOF;
        }

		return res;
    }
}

// sendPacket
int mqttClient::sendPacket(void* socket, const void* buffer, uint32_t size)
{
	const int res = send(*((int*)socket), buffer, size, 0);

    if( res < 0 )
        LogError("Failed to send %u bytes on socket (errno %i - %s)", size, errno, strerror(errno));
        
    return res;
}

// sendPacketSSL
int mqttClient::sendPacketSSL(void* socket, const void* buffer, uint32_t size)
{
    const int res = SSL_write((SSL*)socket, buffer, size);

    if( res <= 0 )
        LogError("Failed to send %u bytes on SSL socket (%s)", size, ERR_reason_error_string(ERR_get_error()));

    return res;
}

// Subscribe
bool mqttClient::Subscribe( string_view topic )
{
    uint16_t msg_id = 0;

    if( mqtt_subscribe(mSession, topic.data(), &msg_id) <= 0 )
    {
        LogError("MQTT failed to send subscribe request for topic '%s' to %s", topic.data(), mURL.c_str());
        return false;
    }

    const int msg_len = readPacket(mConfig.timeout);

	if( msg_len < 0 )
    {
        LogWarning("MQTT did not receive SUBACK for topic '%s' from %s", topic.data(), mURL.c_str());
        return false;
    }

    const uint8_t msg_type = MQTTParseMessageType(mRxBuffer);

    if( msg_type != MQTT_MSG_SUBACK )
    {
        LogError("MQTT expected SUBACK for topic %s (received %s message)", topic.data(), mqtt_message::type_string(msg_type));
        return false;
    }

	const uint16_t msg_rx = mqtt_parse_msg_id(mRxBuffer);

	if( msg_id != msg_rx )
    {
        LogError("MQTT expected SUBACK for topic %s with msg_id=%hu (received msg_id=%hu)", topic.data(), msg_id, msg_rx);
        return false;
    }

    LogSuccess("MQTT subscribed to topic '%s' from %s", topic.data(), mURL.c_str());
    return true;
}

// Unsubscribe
bool mqttClient::Unsubscribe( string_view topic )
{
    return true;
}

// Publish
bool mqttClient::Publish( string_view topic, string_view msg, uint8_t qos, bool retain)
{
    uint16_t msg_id = 0;

    if( mqtt_publish_with_qos(mSession, topic.data(), msg.data(), retain ? 1 : 0, qos, &msg_id) <= 0 )
    {
        LogError("MQTT failed to publish %zu-byte message to topic '%s'", msg.size(), topic.data());
        return false;
    }

    if( qos == 1 )
    {
        // PUBACK
        const int msg_len = readPacket(mConfig.timeout);

        if( msg_len < 0 )
        {
            LogWarning("MQTT did not receive PUBACK for publishing to topic '%s' with QOS=%hhu", topic.data(), qos);
            return false;
        }

        const uint8_t msg_type = MQTTParseMessageType(mRxBuffer);

        if( msg_type != MQTT_MSG_PUBACK )
        {
            LogError("MQTT expected PUBACK for topic '%s' (received %s message)", topic.data(), mqtt_message::type_string(msg_type));
            return false;
        }

        const uint16_t msg_rx = mqtt_parse_msg_id(mRxBuffer);

        if( msg_id != msg_rx )
        {
            LogError("MQTT expected PUBACK for topic %s with msg_id=%hu (received msg_id=%hu)", topic.data(), msg_id, msg_rx);
            return false;
        }
    }
    else if( qos == 2 )
    {
        // PUBREC
        int msg_len = readPacket(mConfig.timeout);

        if( msg_len < 0 )
        {
            LogWarning("MQTT did not receive PUBREC for publishing to topic '%s' with QOS=%hhu", topic.data(), qos);
            return false;
        }

        uint8_t msg_type = MQTTParseMessageType(mRxBuffer);

        if( msg_type != MQTT_MSG_PUBREC )
        {
            LogError("MQTT expected PUBREC for topic '%s' (received %s message)", topic.data(), mqtt_message::type_string(msg_type));
            return false;
        }

        uint16_t msg_rx = mqtt_parse_msg_id(mRxBuffer);

        if( msg_id != msg_rx )
        {
            LogError("MQTT expected PUBREC for topic %s with msg_id=%hu (received msg_id=%hu)", topic.data(), msg_id, msg_rx);
            return false;
        }

        // PUBREL
        if( mqtt_pubrel(mSession, msg_id) <= 0 )
        {
            LogError("MQTT failed to send PUBREL on topic '%s' for msg_id=%hu with QOS=%hhu", topic.data(), msg_id, qos);
            return false;
        }

        // PUBCOMP
        msg_len = readPacket(mConfig.timeout);

        if( msg_len < 0 )
        {
            LogWarning("MQTT did not receive PUBCOMP for publishing to topic '%s' with QOS=%hhu", topic.data(), qos);
            return false;
        }

        msg_type = MQTTParseMessageType(mRxBuffer);

        if( msg_type != MQTT_MSG_PUBCOMP )
        {
            LogError("MQTT expected PUBCOMP for topic '%s' (received %s message)", topic.data(), mqtt_message::type_string(msg_type));
            return false;
        }

        msg_rx = mqtt_parse_msg_id(mRxBuffer);

        if( msg_id != msg_rx )
        {
            LogError("MQTT expected PUBCOMP for topic %s with msg_id=%hu (received msg_id=%hu)", topic.data(), msg_id, msg_rx);
            return false;
        }
    }

    return true;
}


} // namespace ion
