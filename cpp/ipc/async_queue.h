/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_ASYNC_QUEUE_H_
#define __ION_ASYNC_QUEUE_H_

#include <deque>
#include <mutex>
#include <condition_variable>


namespace ion
{

/**
 * Asynchronous queue with thread-safe locking that blocks when waiting
 * to pop items from the queue, or pushing new items to the queue when full.
 * The maximum queue size is only enforced if a max dimension is specified
 * during construction, otherwise the queue can grow to unbounded depths.
 */
template<typename T> class AsyncQueue {
public:
    AsyncQueue(size_t max_size=0) : mMaxSize(max_size) {}

    inline void push(T item) {
        std::unique_lock<std::mutex> lock(mMutex);
        if (mMaxSize) mNotFull.wait(lock, [&]{ return mDeque.size() < mMaxSize; });
        mDeque.push_back(std::move(item));
        mNotEmpty.notify_one();
    }

    inline T pop() {
        std::unique_lock<std::mutex> lock(mMutex);
        mNotEmpty.wait(lock, [&]{ return !mDeque.empty(); });
        T item = std::move(mDeque.front());
        mDeque.pop_front();
        if (mMaxSize) mNotFull.notify_one();
        return item;
    }

    inline bool try_pop(T &out) {
        std::lock_guard<std::mutex> lock(mMutex);
        if (mDeque.empty()) return false;
        out = std::move(mDeque.front());
        mDeque.pop_front();
        if (mMaxSize) mNotFull.notify_one();
        return true;
    }

private:
    std::mutex mMutex;
    std::condition_variable mNotEmpty, mNotFull;
    std::deque<T> mDeque;
    size_t mMaxSize; // 0 = unbounded
};

template <typename T> using async_queue = AsyncQueue<T>;

} // namespace ion

#endif
