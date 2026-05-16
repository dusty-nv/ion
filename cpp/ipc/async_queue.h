/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_ASYNC_QUEUE_H_
#define __ION_ASYNC_QUEUE_H_

#include <mutex>
#include <condition_variable>


namespace ion
{

/**
 * Asynchronous queue with thread-safe locking that blocks when waiting
 * to pop items from the queue, and operates a lightweight linked-list
 * using a `next` pointer assumed to be a member of the container type.
 */
template<typename T> class AsyncQueue 
{
public:
    AsyncQueue() : head(NULL), tail(NULL) {}

    inline void push(T* item) {
        std::unique_lock<std::mutex> lock(mutex);
        item->next = NULL;
        if(tail) tail->next = item;
        tail = item;
        if(!head) head = tail;
        notEmpty.notify_one(); // TODO multi-consumer
    }

    inline T* pop() {
        std::unique_lock<std::mutex> lock(mutex);
        notEmpty.wait(lock, [&]{ return head != NULL; });
        T* item = head;
        if(head == tail) tail = NULL;
        head = item->next;
        item->next = NULL;
        return item;
    }

private:
    T *head, *tail;
    std::mutex mutex;
    std::condition_variable notEmpty;
};

template <typename T> using async_queue = AsyncQueue<T>;

} // namespace ion

#endif
