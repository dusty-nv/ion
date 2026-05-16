/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/request.h>
#include <ion/request_signer.h>
#include <ion/http_status.h>
#include <ion/logging.h>

#include <curl/curl.h>


namespace ion
{

// curl buffer write callback
static size_t curl_write( void* ptr, size_t size, size_t nmemb, void* userdata ) 
{
    size_t real_size = size * nmemb;
    std::string* resp = static_cast<std::string*>(userdata);
    resp->append(static_cast<char*>(ptr), real_size);
    return real_size;
}

// send request
Request::Response Request::Send(string_view host, string_view path, 
                                const Request::Query& query,
                                const Request::Headers& headers,
                                string_view body)
{
    Response resp;

    string url = "https://"; 
    string sep = "?";

    url += host;
    url += path;

    // concatenate query params
    for( const auto &kv : query )
    {
        url += sep + kv.first + "=" + kv.second;  // TODO escaping
        sep = "&";
    }

    LogDebug("Request URL:    %s", url.c_str());

    // append headers into CURL list
    curl_slist* curl_headers = NULL;

    for( const auto &kv : headers ) 
    {
        string h = kv.first + ": " + kv.second;
        LogDebug("Request Header: %s", h.c_str());
        curl_headers = curl_slist_append(curl_headers, h.c_str());
    }

    // configure CURL options
    CURL* curl = curl_easy_init();  
    
    if( !curl ) 
    {    
        resp.status_code = -CURLE_FAILED_INIT;
        resp.status = "curl_easy_init() failed";

        LogError("%s", resp.status.c_str());
        curl_slist_free_all(curl_headers);
        return resp;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, curl_headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write);
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, curl_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.text);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &resp.headers);

    if( !body.empty() ) 
    {
        curl_easy_setopt(curl, CURLOPT_POST, 1);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
    }

    // send request + wait for reply
    resp.status_code = curl_easy_perform(curl);

    if( resp.status_code != CURLE_OK )
    {
        resp.status = curl_easy_strerror((CURLcode)resp.status_code);
        LogError("Failed to send request - curl error %i (%s)", resp.status_code, resp.status.c_str());
        resp.status_code = -resp.status_code;
        return resp;
    }
    else
    {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &resp.status_code);
        resp.status = HttpStatus::reasonPhrase(resp.status_code);
        ion::LogLevel level = ion::LOG_DEBUG;

        if( !resp.ok() ) 
        {
            LogError("Request Status %i - %s (%s)", resp.status_code, resp.status.c_str(), url.c_str());
            level = ion::LOG_ERROR;
        }

        LogMessageLevel(level, "Response Headers: %s", resp.headers.c_str());
        LogMessageLevel(level, "Response Code:  %i (%s)", resp.status_code, resp.status.c_str());
        LogMessageLevel(level, "Response Body:  %s", resp.text.c_str());
    }

    curl_easy_cleanup(curl);
    curl_slist_free_all(curl_headers);

    return resp;
}

// send (signed)
Request::Response Request::Send(string_view host, string_view path, 
                                const Request::Query& query,
                                string_view body,
                                string_view api_key, 
                                string_view api_secret)
{
    // populate default headers
    Headers headers = {{"Accept", "application/json"}};

    if( !body.empty() )
        headers["content-type"] = "application/json";

    headers["x-version"] = "v2";

    // generate signed headers
    SignRequest(host, path, query, headers, body, api_key, api_secret);
    
    // send request
    return Send(host, path, query, headers, body);
}

} // namespace ion
