/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_THREAD_H__
#define __ION_THREAD_H__

#include <ion/config.h>
#include <pthread.h>
#include <thread>


namespace ion::thread
{

/**
 * States of the thread lifecycle
 */
enum ThreadState
{
	THREAD_NULL = 0,  /**< Thread has not yet been created */
	THREAD_INIT,      /**< Thread execution has begun, but is initializing resources */
	THREAD_RUNNING,   /**< Thread is running its main loop */
	THREAD_STOP,      /**< Thread is flagged to stop execution */
	THREAD_STOPPED,   /**< Thread has stopped execution (normal termination) */
	THREAD_ERROR      /**< Thread has stopped execution (abnormal termination) */
};

/**
 * Static class for managing thread priority, affinity, and realtime scheduler.
 * It can manage settings for either the current thread or one provided from a 
 * pthread_t handle or std::thread instance. Enabling realtime priority requires
 * root access or that the application had the capability set prior to launch.
 */
class Thread
{
public:
    /**
	 * Get the minimum priority level avaiable (for SCHED_FIFO - typically 1)
	 */
	static int GetMinPriority();

    /**
	 * Get the maximum priority level available (for SCHED_FIFO - typically 99)
	 */
	static int GetMaxPriority();

	/**
	 * Get the priority level of the current or specified thread.
	 * @param thread The pthread_t handle, or by default the current thread.
	 */
	static int GetPriority( pthread_t* thread=NULL );
 
	/**
	 * Set the priority level of the thread and enable it with `SCHED_FIFO`.
     * This needs root access or the binary enabled with `CAP_SYS_NICE` capability:
     *
     *      sudo setcap 'cap_sys_nice=eip' <application>
     *      getcap <application>  (confirms changes)
     *
     * @note If you rebuild the binary, `CAP_SYS_NICE` will need set again.
	 * @param thread The pthread_t handle, or by default the current thread.
	 */
	static bool SetPriority( int priority, pthread_t* thread=NULL );

    /**
	 * Lock the current or specified thread's affinity to a CPU core.
	 * @param cpu The CPU core to lock the thread to.
	 * @param thread The pthread_t handle, or by default the current thread.
	 */
	static bool SetAffinity( uint32_t cpu, pthread_t* thread=NULL );

    /**
	 * Returns which CPU core the current thread is actively running on.
	 * This can change frequently unless the affinity is locked or the
	 * thread has been set to run with a high priority.
	 */
	static int GetActiveCPU();

	/**
	 * Returns the number of CPU cores (or how many cores are available to the process)
	 * This is typically used a factor in determining the limit of concurrent threads.
	 */
	static int GetNumCPU();

    /**
     * Returns the thread ID of the currently running thread that calls this function.
     * @note pthread_t is a uint64 typedef and equivalent to `std::thread::native_handle()`
     */
    static inline pthread_t GetCurrent()	{ return pthread_self(); }

    /**
	 * Prime the system for realtime use by locking a large group of pages into memory.
	 * The amount of memory pre-allocated can be specified and defaults to 200 MiB.
	 */
	static void InitRealtime( size_t preallocation=200 << 20 );

    /**
     * Flag a thread to stop through its ThreadState variable and optionally wait for it
     * to exit and re-join the calling thread (the timeout is in milliseconds)
     */
    static bool Stop( uint32_t& state, int timeout=0 );

    /**
	 * Yield execution of the thread being called from for a number of milliseconds.
	 * Time asleep may vary especially at lower durations, and depending on the platform.
	 */
	static void Yield( unsigned int ms );
};

} // namespace ion

namespace ion { using namespace ion::thread; }

#endif
