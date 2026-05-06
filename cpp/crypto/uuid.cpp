/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/uuid.h>
#include <uuid/uuid.h>
#include <openssl/sha.h>

#include <array>
#include <random>
#include <iomanip>
#include <sstream>
#include <cstring>


namespace ion
{

// uuid1
string uuid1() 
{
    uuid_t u;
    uuid_generate_time(u);                  
    char buf[37];
    uuid_unparse_lower(u, buf);
    return std::string(buf);
}

// uuid4
string uuid4() 
{
    std::array<uint8_t, 16> bytes;
    static thread_local std::mt19937_64 rng{std::random_device{}()};

    for( size_t i=0; i < bytes.size(); i += 8 ) 
    {
        uint64_t r = rng();

        for( size_t j=0; j < 8 && (i + j) < bytes.size(); ++j )
            bytes[i + j] = static_cast<uint8_t>((r >> (8 * j)) & 0xFF);
    }

    // Set version to 4 (UUID version 4)
    bytes[6] = (bytes[6] & 0x0F) | 0x40;

    // Set variant to RFC 4122 (10xxxxxx)
    bytes[8] = (bytes[8] & 0x3F) | 0x80;

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    
    for( auto b : bytes )  
        oss << std::setw(2) << static_cast<int>(b);
    
    return oss.str(); // 32-char lowercase hex string
}

// uuid5
string uuid5( const string& namespace_uuid, const string& name ) 
{
    unsigned char ns_bytes[16];
    
    if( !uuid_parse(namespace_uuid, ns_bytes) ) 
    {
        // fallback: use namespace UUID of URL from RFC 4122
        return uuid5_url(name);
    }

    // digest = SHA1(namespace_bytes + name)
    SHA_CTX ctx;
    unsigned char hash[SHA_DIGEST_LENGTH];

    SHA1_Init(&ctx);
    SHA1_Update(&ctx, ns_bytes, 16);
    SHA1_Update(&ctx, (const unsigned char*)name.data(), name.size());
    SHA1_Final(hash, &ctx);

    unsigned char uuid[16];
    memcpy(uuid, hash, 16);

    uuid[6] = (uuid[6] & 0x0F) | 0x50; // set version to 5 (0101)
    uuid[8] = (uuid[8] & 0x3F) | 0x80; // set variant to RFC 4122

    return uuid_string(uuid);
}

// uuid_parse
bool uuid_parse( const string& uuid, unsigned char out[16] ) 
{
    // remove '-' and parse hex pairs
    string s;

    for( char c : uuid ) 
        if( c != '-' ) 
            s.push_back(c);

    if( s.size() != 32 ) 
        return false;

    for( size_t i = 0; i < 16; i++ ) 
    {
        unsigned int byte;
        std::stringstream ss;
        ss << std::hex << s.substr(i * 2, 2);
        ss >> byte;
        out[i] = static_cast<unsigned char>(byte & 0xFF);
    }

    return true;
}

// uuid_string
string uuid_string( const unsigned char b[16] ) 
{
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');

    for( int i = 0; i < 16; i++ ) 
    {
        ss << std::setw(2) << (int)b[i];

        if( i == 3 || i == 5 || i == 7 || i == 9 ) 
            ss << '-';
    }

    return ss.str();
}

} // namespace ion
