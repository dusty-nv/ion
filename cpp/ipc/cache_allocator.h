/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CACHE_ALLOCATOR_H_
#define __ION_CACHE_ALLOCATOR_H_

#include <ion/config.h>


namespace ion
{

/**
 * Lock-free memory manager that allocates a reserve capacity of objects
 * with lifecycle tracking via a linked list that uses a `next` pointer
 * provided as a member of the container objects used by the allocator.
 */
template<typename T> class CacheAllocator 
{
public:
    inline CacheAllocator();
    inline CacheAllocator(size_t capacity);
    inline ~CacheAllocator();

    inline bool Alloc(size_t capacity);
    inline void Release();
    inline void Reset();

    inline T* Next();
    inline void Free(T* item);

private:
    T *head, *tail, *heap;
    size_t capacity;
    std::mutex mutex;
};

template <typename T> using cache_allocator = CacheAllocator<T>;

} // namespace ion

#include <ion/cache_allocator.hpp>

#endif
