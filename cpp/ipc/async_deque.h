/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_ASYNC_DEQUE_H_
#define __ION_ASYNC_DEQUE_H_

#include <deque>
#include <mutex>
#include <chrono>
#include <type_traits>
#include <condition_variable>


namespace ion
{

/**
 * Asynchronous deque with thread-safe locking that blocks when waiting
 * to pop items from the queue, or pushing new items to the queue when full.
 * The maximum queue size is only enforced if a max capacity is specified
 * during construction, otherwise the queue can grow to unbounded depths.
 */
template<typename T> class AsyncDeque
{
public:
    AsyncDeque(size_t capacity=0) : maxSize(capacity) {}

    inline void push(T item) {
        std::unique_lock<std::mutex> lock(mutex);
        if(maxSize) notFull.wait(lock, [&]{ return deque.size() < maxSize; });
        deque.push_back(std::move(item));
        notEmpty.notify_one();
    }

    inline T pop() {
        std::unique_lock<std::mutex> lock(mutex);
        notEmpty.wait(lock, [&]{ return !deque.empty(); });
        T item = std::move(deque.front());
        deque.pop_front();
        if(maxSize) notFull.notify_one();
        return item;
    }

    bool pop(T& out, int timeout) {
        std::unique_lock<std::mutex> lock(mutex);
        const bool ready = notEmpty.wait_for(lock, std::chrono::milliseconds(timeout), [&]{ return !deque.empty(); });
        if(!ready) return false;
        out = std::move(deque.front());
        deque.pop_front();
        if(maxSize) notFull.notify_one();
        return true;
    }

    template<typename U = T, typename = std::enable_if_t<std::is_pointer<U>::value>>
    U pop(int timeout) {
        U out = nullptr;
        if(pop(out, timeout)) return out;
        return nullptr;
    }

    inline bool try_pop(T &out) {
        std::lock_guard<std::mutex> lock(mutex);
        if(deque.empty()) return false;
        out = std::move(deque.front());
        deque.pop_front();
        if(maxSize) notFull.notify_one();
        return true;
    }

private:
    std::mutex mutex;
    std::condition_variable notEmpty, notFull;
    std::deque<T> deque;
    size_t maxSize; // 0 = unbounded
};

template <typename T> using async_deque = AsyncDeque<T>;

} // namespace ion

#endif
