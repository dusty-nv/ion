/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/uuid.h>
#include <ion/hash.h>
#include <ion/logging.h>
#include <ion/request_signer.h>

#include <sstream>
#include <map>


namespace ion
{
    
// URL-encode: percent-encode all characters except ALPHA / DIGIT / - . _ ~
static string url_encode(const string &s) 
{
    std::ostringstream o;
    const char *hex = "0123456789ABCDEF";
    for (unsigned char c : s) {
        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_' || c == '~') {
            o << c;
        } else {
            o << '%' << hex[c >> 4] << hex[c & 0xF];
        }
    }
    return o.str();
}


// Build sign string from params map and uri
static string build_sign_string(const std::map<string, string>& sign_params, 
                                string_view uri, string_view body) 
{
    // sorted_map is provided by std::map ordering
    std::vector<string> parts;

    for( const auto &p : sign_params )
        parts.push_back(p.first + "=" + p.second);

    string joined(uri);
    string sep("&");

    if( !uri.empty() )
        joined += sep;

    for( size_t i = 0; i < parts.size(); ++i ) 
    {
        joined += parts[i];

        if( i + 1 < parts.size() ) 
            joined += sep;
    }

    if( !body.empty() )
    {
        const string body_hash = ion::md5(body);
        joined += sep + body_hash;

        LogDebug("Request Body:   %s", body.data());
        LogDebug("Request Body:   <MD5> %s", body_hash.c_str());
    }

    // URL-encode entire string (safe='')
    return url_encode(joined);
}

// Main calc_signature equivalent
void SignRequest(string_view host, string_view path,
                 const Request::Query& query,
                 Request::Headers& headers,
                 string_view body,
                 string_view api_key,
                 string_view api_secret)
{
    Request::Headers sign_headers;

    sign_headers["x-app-key"] = api_key;
    sign_headers["x-timestamp"] = ion::timefmt(ion::ISO8601, false); // UTC
    sign_headers["x-signature-version"] = "1.0";
    sign_headers["x-signature-algorithm"] = "HMAC-SHA1";

    // build uuid name = hostname + uuid1-like
    char hn[256];

    if (gethostname(hn, sizeof(hn)) != 0) 
        strncpy(hn, "localhost", sizeof(hn));

    const string name = string(hn) + ion::uuid1();
    sign_headers["x-signature-nonce"] = ion::uuid5_url(name);

    // merge sign headers into output headers
    for( auto &kv : sign_headers ) 
        headers[kv.first] = kv.second;

    // DO NOT put Host into headers object for outbound header list
    std::map<string, string> signing_map;

    signing_map["host"] = host;

    for( const auto &kv : sign_headers ) 
        signing_map[kv.first] = kv.second;

    for( const auto &kv : query ) 
        signing_map[kv.first] = kv.second;

    // generate encrypted signing string
    const string sign_str = build_sign_string(signing_map, path, body);
    const string signature = ion::hmac_sha1(string(api_secret) + "&", sign_str);

    LogDebug("Request Header: <signing> %s", sign_str.c_str());
    
    headers["x-signature"] = signature;
}

} // namespace ion