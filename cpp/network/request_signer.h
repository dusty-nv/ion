/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_REQUEST_SIGNER_H_
#define __ION_REQUEST_SIGNER_H_

#include <ion/request.h>


namespace ion
{
    /**
    * Compute signed request headers from the message contents
    * using the provided secret key and HMAC-SHA1 encryption.
    *
    * This also encodes identifiers of the local device footprint
    * from its hostname, time and MAC address (UUIDv1)
    *
    * The signatures will be added to the reference headers.
    */
    void SignRequest(string_view host, string_view path,
                     const Request::Query& query,
                     Request::Headers& headers,
                     string_view body,
                     string_view api_key, 
                     string_view api_secret);
}

#endif