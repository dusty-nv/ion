/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_DATETIME_H_
#define __ION_DATETIME_H_

#include <ctime>
#include <string>


inline std::string localtime_str()
{
    char str[20];

    std::time_t t = std::time(nullptr);
    std::strftime(str, sizeof(str), "%Y-%m-%d %H:%M:%S", std::localtime(&t));

    return std::string(str);
}


#endif