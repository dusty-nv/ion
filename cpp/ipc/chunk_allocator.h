/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CHUNK_ALLOCATOR_H_
#define __ION_CHUNK_ALLOCATOR_H_

#include <ion/config.h>


namespace ion
{

/*
 * Container for a memory chunk from which smaller objects
 * can be allocated out of until it has reached full capacity.
 */
template<typename T=uint8_t> 
class Chunk
{
public:
    inline Chunk(size_t size=0);
    inline ~Chunk();

    inline T* Alloc(size_t size);

    inline bool Reserve(size_t size);
    inline bool Resides(const T* ptr) const;
    inline void Release();
    
    T*     data;
    size_t size;
    size_t capacity;

    Chunk<T>* next;
};

/**
 * Memory allocator that grows by reserving additional chunks
 * of memory as needed, and fullfilling requests from those chunks
 * until they are at full capacity.  This reduces the rate of malloc()
 * calls and having to reallocate/move objects as they are streamed in.
 */
template<typename T=uint8_t> 
class ChunkAllocator 
{
public:
    inline ChunkAllocator(size_t chunk_size=0);
    inline ~ChunkAllocator();

    template<typename U> 
    inline U* Alloc(Chunk<T>** chunk=NULL);
    inline T* Alloc(size_t size, Chunk<T>** chunk=NULL);

    inline void Release();

    inline size_t GetSize() const;
    inline size_t GetCapacity() const;
    
    inline Chunk<T>* Find(T* ptr) const;
    inline Chunk<T>* Reserve(T* ptr, size_t size);

    Chunk<T>* chunks;
    Chunk<T>* chunkTail;
    size_t    chunkSize;
};

using chunk_allocator = ChunkAllocator<>;
using chunk_t = Chunk<>;

} // namespace ion

#include <ion/chunk_allocator.hpp>

#endif
