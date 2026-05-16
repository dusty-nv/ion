/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_REQUEST_HPP__
#define __ION_REQUEST_HPP__

#include <ion/request.h>


namespace ion
{

inline bool Request::Response::ok() const {
    return (this->status_code >= 200 && this->status_code < 400);
}

inline ion::json Request::Response::json() const {
    return ion::json::parse(text);
}

inline Request::Response Request::Send(string_view host, string_view path, string_view body)
{
    return Send(host, path, {}, {}, body);
}

inline Request::Response Request::Send(string_view host, string_view path, const ion::json& json)
{
    return Send(host, path, {}, {}, (string_view)json.dump());
}

inline Request::Response Request::Send(string_view host, string_view path, const Query& query, string_view body)
{
    return Send(host, path, query, {}, body);
}

inline Request::Response Request::Send(string_view host, string_view path, const Query& query, const ion::json& json)
{
    return Send(host, path, query, {}, (string_view)json.dump());
}                     

inline Request::Response Request::Send(string_view host, string_view path, const Query& query, const Headers& headers, const ion::json& json)
{
    return Send(host, path, query, headers, (string_view)json.dump());
}

} // namespace ion

#endif