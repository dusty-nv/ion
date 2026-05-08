/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/mqtt.h>
#include <ion/argparse.h>

using mqtt_status = ion::mqtt_status;
using namespace ion;

//
// Test servers from https://www.mqtt-dashboard.com/
//
//   --host broker.hivemq.com --port 1883
//   --host broker.hivemq.com --port 8883 --ssl
//

int main(int argc, char * argv[]) 
{
    auto parser = argparse::ArgumentParser().description("MQTT publish/subscribe client");

    parser.add_argument("-h", "--host").required(true).help("Hostname of the MQTT server");
    parser.add_argument("-p", "--port").type<uint16_t>().def(MQTT_TCP_PORT).help("Port of the MQTT server");
    parser.add_argument("-i", "--id").def(string()).help("Client ID to use for the session");
    parser.add_argument("-u", "--username").def(string()).help("Username for authorized logins");
    parser.add_argument("-P", "--password").def(string()).help("Password for authorized logins");
    parser.add_argument("-m", "--message").def("HELLO WORLD!").help("Message to publish");
    parser.add_argument("-q", "--qos").type<uint8_t>().def(0).help("Set the QOS of published messages");

    parser.add_argument("--publish").help("Topic to publish to");
    parser.add_argument("--subscribe").help("Topic to subscribe to");
    parser.add_argument("--ssl").action(argparse::store_true).help("Enable SSL/TLS connection");
    parser.add_argument("--clean").action(argparse::store_true).help("Start with a clean session");
    parser.add_argument("--timeout").type<uint16_t>().def(MQTT_RX_TIMEOUT).help("Time in seconds between sending pings");
    parser.add_argument("--keep-alive").type<uint16_t>().def(MQTT_KEEP_ALIVE).help("Time in seconds between sending pings");

    parser.add_logging();

    auto args = parser.parse_args(argc, argv);

    // connect to server
    mqttClient client;

    if( !client.Connect({
        .host = args.get_value("host"),
        .port = args.get_value<uint16_t>("port"),
        .id = args.get_value("id"),
        .username = args.get_value("username"),
        .password = args.get_value("password"),
        .ssl = args.get_value<bool>("ssl"),
        .clean = args.get_value<bool>("clean"),
        .timeout = args.get_value<uint16_t>("timeout"),
        .keepAlive = args.get_value<uint16_t>("keep_alive")
    })) 
        return 1;

    // activate subscriptions
    auto subscribe = args.get("subscribe");

    if( subscribe && !client.Subscribe(subscribe.get()) )
        return 1;
    
    return 0;
}

