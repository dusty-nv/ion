/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_MQTT_H__
#define __ION_MQTT_H__

#include <ion/config.h>


namespace ion::mqtt 
{

/**
 * MQTT status/error codes
 */
enum mqtt_status
{
    MQTT_OK = 1,               /**< Request completed successfully */
    MQTT_EOF = 0,              /**< Disconnection or no data read */
    MQTT_ERROR = -1,           /**< An I/O error occurred */
    MQTT_TIMEOUT = -2,         /**< The operation timed out */
};


/**
 * MQTT message types
 */
enum mqtt_message_type
{
    MQTT_CONNECT     = 1<<4,   /**< Connection request sent from client */
    MQTT_CONNACK     = 2<<4,   /**< Connection confirmation from server */
    MQTT_PUBLISH     = 3<<4,   /**< Sent or received message on a topic */
    MQTT_PUBACK      = 4<<4,   /**< Server received published QoS=1 message */
    MQTT_PUBREC      = 5<<4,   /**< Server received published QoS=2 message */
    MQTT_PUBREL      = 6<<4,   /**< Server requests to release message ID */
    MQTT_PUBCOMP     = 7<<4,   /**< Acknowledgement of message ID release */
    MQTT_SUBSCRIBE   = 8<<4,   /**< Client requests to subscribe to topic */
    MQTT_SUBACK      = 9<<4,   /**< Confirmation of topic subscription */
    MQTT_UNSUBSCRIBE = 10<<4,  /**< Client requests to unsubscribe from topic */
    MQTT_UNSUBACK    = 11<<4,  /**< Confirmation of topic unsubscription */
    MQTT_PINGREQ     = 12<<4,  /**< Ping request from client or server */
    MQTT_PINGRESP    = 13<<4,  /**< Ping response to client or server */
    MQTT_DISCONNECT  = 14<<4   /**< Disconnection notification */
};


/**
 * MQTT configuration defaults
 */
constexpr uint16_t MQTT_TCP_PORT = 1883;   /**< MQTT default port (TCP) */
constexpr uint16_t MQTT_SSL_PORT = 8883;   /**< MQTT default port (SSL) */
constexpr uint16_t MQTT_MAX_SIZE = 4096;   /**< MQTT default max message size (bytes) */
constexpr uint16_t MQTT_RX_TIMEOUT = 10;   /**< MQTT default timeout (in seconds) */
constexpr uint16_t MQTT_KEEP_ALIVE = 30;   /**< MQTT default ping interval (in seconds) */


/**
 * MQTT connection configuration
 */
struct mqtt_config
{
    string   host;             /**< Hostname of the MQTT server to connect to */  
    uint16_t port;             /**< Port of the server (`MQTT_TCP_PORT` by default) */
    string   id;               /**< Client ID (defaults to a randomized name) */
    string   username;         /**< Username if authorization required */
    string   password;         /**< Password if authorization required */
    bool     ssl;              /**< Set to true to enable SSL/TLS (false by default) */
    bool     clean;            /**< Start with a clean session and clear retained messages */
    uint16_t timeout;          /**< Receive timeout in seconds (defaults to `MQTT_RX_TIMEOUT`) */
    uint16_t keepAlive;        /**< Seconds between sending pings on no activity (`MQTT_KEEP_ALIVE` by default */
    uint32_t maxMessageSize;   /**< Max message size in bytes (`MQTT_MAX_SIZE` by default) */

    /// Set default options from above
    inline void setDefaults();
    inline void setDefaults(const mqtt_config& config);

    /// Return instance with default settings
    static inline mqtt_config defaults();

    /// Dump configuration to JSON string
    string json(int indent=0) const;
};


/**
 * MQTT message structure
 */
struct mqtt_message
{
    uint8_t  type;      /**< Message type from `mqtt_message_type` enum */
    uint8_t  qos;       /**< Quality-of-service level (0, 1, or 2) */
    uint16_t id;        /**< Unique message ID (only set for qos > 0) */
    uint64_t timestamp; /**< RX timestamp of the packet (in nanoseconds) */
    char*    topic;     /**< Topic name (MQTT_PUBLISH messages only) */
    uint8_t* data;      /**< Payload data (MQTT_PUBLISH messages only) */
    uint32_t size;      /**< Payload size (MQTT_PUBLISH messages only) */

    /// Parse raw MQTT packet into struct
    bool parse(uint8_t* data, uint32_t size, uint32_t rlen, uint8_t rlb);

    /// Extract message type and header size
    static inline uint8_t parse_type(uint8_t* data);
    static inline uint8_t minimum_size(uint8_t type);
    
    /// Return message type code as string
    inline const char* type_str() const;
    static inline const char* type_str(uint8_t type);
};

} // namespace ion::mqtt

#include <ion/mqtt.hpp>
#include <ion/mqtt_client.h>

#endif