/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_VECTOR_H__
#define __ION_VECTOR_H__

#include <ion/config.h>


namespace ion::vectors
{

/**
 * 2D vector type
 */
template<typename T> struct vec2
{
    T x, y;

    inline vec2() : x(0), y(0)  {}
    inline vec2(const T& x, const T& y) : x(x), y(y) {}

    inline bool operator!() { return x && y; }

    template<typename T2>
    inline operator vec2<T2>() const { return vec2<T2>(x,y); }
};


/**
 * 3D vector type
 */
template<typename T> struct vec3
{
    T x, y, z;

    inline vec3() : x(0), y(0), z(0)  {}
    inline vec3(const T& x, const T& y, const T& z) : x(x), y(y), z(z) {}

    inline bool operator!() { return x && y && z; }

    template<typename T2>
    inline operator vec3<T2>() const { return vec3<T2>(x,y,z); }
};


/**
 * 4D vector type
 */
template<typename T> struct vec4
{
    T x, y, z, w;

    inline vec4() : x(0), y(0), z(0), w(0)  {}
    inline vec4(const T& x, const T& y, const T& z, const T& w) : x(x), y(y), z(z), w(w) {}

    inline bool operator!() { return x && y && z && w; }

    template<typename T2>
    inline operator vec4<T2>() const { return vec4<T2>(x,y,z,w); }
};


/* common typedefs */
using int2 = vec2<int>;
using int3 = vec3<int>;
using int4 = vec4<int>;

using uint2 = vec2<uint>;
using uint3 = vec3<uint>;
using uint4 = vec4<uint>;

using float2 = vec2<float>;
using float3 = vec3<float>;
using float4 = vec4<float>;

using double2 = vec2<double>;
using double3 = vec3<double>;
using double4 = vec4<double>;

} // namespace ion

#include <ion/vector.hpp>

#endif