/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CHUNK_ALLOCATOR_HPP_
#define __ION_CHUNK_ALLOCATOR_HPP_

#include <ion/chunk_allocator.h>


namespace ion
{

//-----------------------------------------------------------------------------
// Chunk<T>
//-----------------------------------------------------------------------------
template<typename T> inline Chunk<T>::Chunk(size_t request) : capacity(0)
{
    data = NULL;
    next = NULL;
    size = 0;
    
    if( request > 0 ) {
        if( !Reserve(request) )
            throw std::bad_alloc();
    }
}

// Destructor (free chunk memory)
template<typename T> inline Chunk<T>::~Chunk() 
{
    Release();
}

// Free memory allocated by this chunk
template<typename T> inline void Chunk<T>::Release()
{
    SAFE_FREE(data);
    capacity = 0;
    size = 0;
}

// Allocate memory out of this chunk
template<typename T> inline T* Chunk<T>::Alloc(size_t request)
{
    if( size + request > capacity )
        return NULL;

    T* ptr = (T*)(((uint8_t*)data) + size);
    size += request;
    return ptr;
}

// Reserve storage capacity for this chunk
template<typename T> inline bool Chunk<T>::Reserve(size_t request)
{
    if( !request || data != NULL )
        return false;

    data = (T*)malloc(request);

    if( !data )
        return false;

    capacity = request;
    return true;
}

// Return true if the memory is contained within this chunk
template<typename T> inline bool Chunk<T>::Resides(const T* ptr) const 
{
    return ptr >= data && ptr < (T*)((uint8_t*)data + size - sizeof(T));
}

//-----------------------------------------------------------------------------
// ChunkAllocator
//-----------------------------------------------------------------------------
template<typename T> inline ChunkAllocator<T>::ChunkAllocator(size_t chunk_size)
{
    chunks = NULL;
    chunkTail = NULL;
    chunkSize = chunk_size;
}

// Destructor (releases memory)
template<typename T> inline ChunkAllocator<T>::~ChunkAllocator()
{
    Release();
}

// Free all chunks and memory allocations
template<typename T> inline void ChunkAllocator<T>::Release()
{
    auto chunk = chunks;

    while( chunk != NULL )
    {
        auto next = chunk->next;
        delete chunk;
        chunk = next;
    }

    chunks = NULL;
    chunkTail = NULL;
}

// Allocate one object of the given type and size (may vary)
template<typename T> template<typename U> inline U* ChunkAllocator<T>::Alloc(Chunk<T>** chunkOut)
{
    return (U*)Alloc(sizeof(U), chunkOut);
}

// Allocate memory from a chunk or create a new chunk if full
template<typename T> inline T* ChunkAllocator<T>::Alloc(size_t request, Chunk<T>** chunkOut)
{
    if( !request )
        return NULL;

    // try allocating from last chunk
    if( chunkTail != NULL )
    {
        T* ptr = chunkTail->Alloc(request);

        if( ptr != NULL ) {
            if( chunkOut != NULL ) 
                *chunkOut = chunkTail;
            return ptr;
        }
    }

    // set chunk size if needed
    if( !chunkSize )
    {
        const size_t minChunk = min(1024 * 1024 * 32,   // upper limit of 32MB
                                    sizeof(T) > 1024 ?  // allocate more <1KB
                                    sizeof(T) * 1024 :  // objects, less >1KB
                                    sizeof(T) * 1024 * 1024);

        chunkSize = max(request, minChunk);
    }

    // reserve new chunk
    auto chunk = new Chunk<T>();

    if( !chunk->Reserve(max(request, chunkSize)) )
    {
        delete chunk;
        return NULL;
    }

    // add chunk to list
    if( !chunks )
        chunks = chunk;

    if( chunkTail != NULL )
        chunkTail->next = chunk;

    chunkTail = chunk;

    // allocate request
    T* ptr = chunk->Alloc(request);

    if( !ptr )
        return NULL;

    if( chunkOut != NULL )
        *chunkOut = chunk;

    return ptr;
}

// Reserve a new chunk from existing memory
template<typename T> inline Chunk<T>* ChunkAllocator<T>::Reserve(T* ptr, size_t size)
{
    auto chunk = new Chunk<T>();

    chunk->data = ptr;
    chunk->size = size;
    chunk->capacity = size;

    if( !chunks )
        chunks = chunk;

    if( chunkTail != NULL )
        chunkTail->next = chunk;

    chunkTail = chunk;

    return chunk;
}

// Find which chunk a memory pointer belongs to
template<typename T> inline Chunk<T>* ChunkAllocator<T>::Find(T* ptr) const
{
    for( auto chunk=chunks; chunk != NULL; chunk=chunk->next )
    {
        if( chunk->Contains(ptr) )
            return chunk;
    }

    return NULL;
}

// Get total allocated size across all chunks
template<typename T> inline size_t ChunkAllocator<T>::GetSize() const
{
    size_t size = 0;

    for( auto chunk=chunks; chunk != NULL; chunk=chunk->next )
        size += chunk->size;

    return size;
}

// Get total capacity across all chunks
template<typename T> inline size_t ChunkAllocator<T>::GetCapacity() const
{
    size_t capacity = 0;

    for( auto chunk=chunks; chunk != NULL; chunk=chunk->next )
        capacity += chunk->capacity;

    return capacity;
}

} // namespace ion

#endif
