/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 *
 * Test MQTT servers (https://www.mqtt-dashboard.com)
 *
 *     --host broker.hivemq.com --port 1883
 *     --host broker.hivemq.com --port 8883 --ssl
 */
#include <ion/mqtt.h>
#include <ion/argparse.h>


// import MQTT flags
using namespace ion::mqtt;
using std::string;


void print_info()
{
    printf("\nMQTT message types:\n\n");

    for( uint8_t i=1; i < 15; i++ )
    {
        const uint8_t msg_type = (i << 4);
        printf("  * %-3hhu  %s\n", msg_type, mqtt_message::type_str(msg_type));
    }
}

string repeat(const string& str, uint repeat=1)
{
    if( repeat <= 1 )
        return str;

    string x = str;

    for( uint n=1; n < repeat; n++ )
        x += str;

    return x;
}

int main(int argc, char * argv[]) 
{
    auto parser = argparse::ArgumentParser().description("MQTT publish/subscribe client");

    parser.add_argument("-h", "--host").required(true).help("Hostname of the MQTT server");
    parser.add_argument("-p", "--port").type<uint16_t>().def(MQTT_TCP_PORT).help("Port of the MQTT server");
    parser.add_argument("-i", "--id").def(string()).help("Client ID to use for the session");
    parser.add_argument("-u", "--username").def(string()).help("Username for authorized logins");
    parser.add_argument("-P", "--password").def(string()).help("Password for authorized logins");
    parser.add_argument("-m", "--message").def(string("HELLO WORLD!")).help("Message to publish");
    parser.add_argument("-I", "--interval").type<double>().def(3.0).help("Publishing rate (in seconds)");
    parser.add_argument("-q", "--qos").type<uint8_t>().def((uint8_t)0).help("Set the QOS of published messages");

    parser.add_argument("--publish").help("Topic to publish to");
    parser.add_argument("--subscribe").help("Topic to subscribe to");
    parser.add_argument("--ssl").action(argparse::store_true).help("Enable SSL/TLS connection");
    parser.add_argument("--clean").action(argparse::store_true).help("Start with a clean session");
    parser.add_argument("--timeout").type<uint16_t>().def(MQTT_RX_TIMEOUT).help("Time in seconds between sending pings");
    parser.add_argument("--keep-alive").type<uint16_t>().def(MQTT_KEEP_ALIVE).help("Time in seconds between sending pings");
    parser.add_argument("--build-info").action(argparse::store_true).help("Print diagnostic build info and exit");

    parser.add_logging();

    auto args = parser.parse_args(argc, argv);

    if( args.get_value<bool>("build_info") )
    {
        print_info();
        return 0;
    }

    // connect to server
    ion::mqttClient client;

    if( !client.Connect({
        .host = args.get_value("host"),
        .port = args.get_value<uint16_t>("port"),
        .id = args.get_value("id"),
        .username = args.get_value("username"),
        .password = args.get_value("password"),
        .ssl = args.get_value<bool>("ssl"),
        .clean = args.get_value<bool>("clean"),
        .timeout = args.get_value<uint16_t>("timeout"),
        .keepAlive = args.get_value<uint16_t>("keep_alive"),
        /*.maxMessageSize = 16383*/
    })) 
        return 1;

    // parse publisher options
    auto pub_value = args.get("publish");
    auto pub_topic = pub_value ? pub_value.get() : string();
    
    const string pub_text = repeat(args.get_value("message"), 1);
    const double pub_time = args.get_value<double>("interval");
    const uint8_t pub_qos = args.get_value<uint8_t>("qos");

    // setup topic subscriptions
    auto subscribe = args.get("subscribe");
    const int sub_timeout = pub_value ? pub_time : MQTT_TIMEOUT;

    if( subscribe && !client.Subscribe(subscribe.get()) )
        return 1;

    // messaging loop
    double last_pub = 0;
    
    while( true )
    {
        if( pub_value )
        {
            const double now = ion::time_now();

            if( now - last_pub >= pub_time )
            {
                const string pub_msg = ion::timefmt() + " " + pub_text;
                LogInfo("Publishing message to topic '%s' (qos=%hhu size=%zu)   %s", pub_topic.c_str(), pub_qos, pub_msg.size(), pub_msg.c_str());
                
                if( client.Publish(pub_topic, pub_msg, pub_qos) )
                    last_pub = now;
            }
        }

        if( subscribe )
        {
            ion::mqtt_message msg;

            const int res = client.Read(&msg, sub_timeout);

            if( res == MQTT_OK )
            {
                if( msg.type == MQTT_PUBLISH ) {
                    LogInfo("Received %s message on '%s' (qos=%hhu size=%u)   %s", msg.type_str(), msg.topic, msg.qos, msg.size, msg.data);
                }
                else {
                    LogInfo("Received %s message", msg.type_str());
                }
            }
            else if( res == MQTT_EOF ) {
                break;
            }
        }
    }
    
    return 0;
}

