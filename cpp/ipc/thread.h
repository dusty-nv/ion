/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_THREAD_H_
#define __ION_THREAD_H_

#include <ion/config.h>
#include <pthread.h>


namespace ion
{

/**
 * Function pointer typedef representing a thread's main entry point.
 * A user-defined parameter is passed through such that the user can 
 * pass data or other value to their thread so that it can self-identify.
 * @ingroup ipc
 */
typedef void* (*ThreadEntry)( void* user_param );


/**
 * Thread class for launching an asynchronous operating-system dependent thread.
 * To make your own thread, provide a function pointer of the thread's entry point,
 * or inherit from this class and implement your own Run() function.
 * @ingroup ipc
 */
class Thread
{
public:
	/**
	 * Default constructor
	 */
	Thread();

	/**
	 * Destructor (automatically stops the thread)
	 */
	virtual ~Thread();

	/**
	 * User-implemented thread main() function.
	 */
	virtual void Run();

	/**
	 * Start the thread.  This will asynchronously call the Run() function.
	 * @result False if an error occurred and the thread could not be started.
	 */
	bool Start();

	/**
	 * Start the thread, utilizing an entry function pointer provided by the user. 
	 * @result False if an error occurred and the thread could not be started.
	 */
	bool Start( ThreadEntry entry, void* user_param=NULL );
	
	/**
	 * Signal for the thread to stop running.
	 * If wait is true, Stop() will block until the thread has exited.
	 */
	void Stop( bool wait=false );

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
	 * @param thread The thread, or if NULL, the currently running thread.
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
	 * @param thread The thread, or if NULL, the currently running thread.
	 */
	static bool SetPriority( int priority, pthread_t* thread=NULL );

    /**
	 * Lock the current or specified thread's affinity to a CPU core.
	 * @param cpu The CPU core to lock the thread to.
	 * @param thread The thread, or if NULL, the currently running thread.
	 */
	static bool SetAffinity( unsigned int cpu, pthread_t* thread=NULL );

    /**
	 * Look up which CPU core the thread is running on.
	 */
	static int GetCPU();

    /**
	 * Prime the system for realtime use by locking a large group of pages into memory.
	 */
	static void InitRealtime();

	/**
	 * Yield execution of the thread being called from for a number of milliseconds.
	 * Time asleep may vary especially at lower durations, and depending on the platform.
	 */
	static void Yield( unsigned int ms );

    /**
	 * Get the thread identifier or handle.
	 */
	inline pthread_t* getID()                  { return &mThreadID; }

    /**
	 * Get this thread's priority level.
	 */
	inline int getPriority()                   { return Thread::GetPriority(getID()); }

    /**
	 * Set this thread's priority level and enable it with `SCHED_FIFO`.
     * This requires root permissions (or `CAP_SYS_NICE` capability)
     * @see SetPriority for instructions on setting `CAP_SYS_NICE`
	 */
	bool setPriority( int priority )           { return Thread::SetPriority(priority, getID()); }

	/**
	 * Lock this thread to a CPU core.
	 */
	bool setAffinity( unsigned int cpu )       { return Thread::SetAffinity(cpu, getID()); }


protected:
	static void* DefaultEntry( void* param );

	pthread_t mThreadID;
	bool mThreadStarted;
};

} // namespace ion

#endif
