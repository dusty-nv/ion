/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_REQUEST_H__
#define __ION_REQUEST_H__

#include <ion/config.h>
#include <ion/ordered_map.h>
#include <ion/json.h>


namespace ion
{

/**
 * HTTP requests using CURL and message signing.
 */
class Request
{
public:
    using Headers = ion::ordered_map<string, string>;
    using Query = ion::ordered_map<string, string>;

    struct Response 
    {
        int status_code;

        string status;
        string headers;
        string text;
        
        inline bool ok() const;
        inline ion::json json() const;
    };

    static inline Response Send(string_view host, string_view path, string_view body);
    static inline Response Send(string_view host, string_view path, const ion::json& json);

    static inline Response Send(string_view host, string_view path, 
                                const Query& query, string_view body);

    static inline Response Send(string_view host, string_view path, 
                                const Query& query, const ion::json& json);

    static inline Response Send(string_view host, string_view path, 
                                const Query& query, const Headers& headers,
                                const ion::json& json);

    static Response Send(string_view host, string_view path, 
                         const Query& query, const Headers& headers,
                         string_view body);

    static Response Send(string_view host, string_view path, 
                         const Query& query,
                         string_view body,
                         string_view api_key, 
                         string_view api_secret);
};

} // namespace ion

#include <ion/request.hpp>

#endif