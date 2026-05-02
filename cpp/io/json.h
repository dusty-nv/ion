/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_JSON_H_
#define __ION_JSON_H_

#include <ion/json.hpp>

namespace ion
{
    using json = nlohmann::ordered_json;
    using ordered_json = nlohmann::ordered_json;
    using alphabetic_json = nlohmann::json;
}

#endif