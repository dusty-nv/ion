/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CACHE_ALLOCATOR_HPP_
#define __ION_CACHE_ALLOCATOR_HPP_

#include <ion/cache_allocator.h>


namespace ion
{

// constructor
template<typename T> inline CacheAllocator<T>::CacheAllocator() : CacheAllocator(0) 
{

}

// constructor
template<typename T> inline CacheAllocator<T>::CacheAllocator(size_t capacity) : heap(NULL), head(NULL), tail(NULL)
{
    this->capacity = 0;

    if( capacity > 0 && !Alloc(capacity) )
        throw std::bad_alloc();
}

// destructor
template<typename T> inline CacheAllocator<T>::~CacheAllocator()
{
    Release();
}

// Alloc
template<typename T> inline bool CacheAllocator<T>::Alloc(size_t capacity)
{
    if( capacity == 0 ) 
        return false;
    else if( capacity == this->capacity ) {
        Reset();
        return true;
    }

    Release();
    heap = (T*)malloc(capacity * sizeof(T));

    if( !heap )
        return false;

    this->capacity = capacity;
    Reset();
    return true;
}

// Release
template<typename T> inline void CacheAllocator<T>::Release()
{
    if( heap != NULL )
        ::free(heap);

    heap = head = tail = NULL;
    capacity = 0;
}

// Reset
template<typename T> inline void CacheAllocator<T>::Reset()
{
    const size_t last = capacity - 1;

    for( size_t n=0; n < last; n++ )
        (heap + n)->next = heap + n + 1;

    head = heap;
    tail = heap + last;

    tail->next = NULL;
}

// Next
template<typename T> inline T* CacheAllocator<T>::Next()
{
    if( !head || !head->next )
        return NULL;

    T* item = head;
    head = head->next;
    item->next = NULL;

    return item;
}

// Free
template<typename T> inline void CacheAllocator<T>::Free(T* item)
{
    std::unique_lock<std::mutex> lock(mutex);
    
    if( !head )
        head = tail;

    item->next = NULL;
    tail->next = item;
    tail = item;
}

} // namespace ion

#endif
