/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
 
#include <ion/thread.h>
#include <ion/logging.h>

#include <sys/mman.h>
#include <pthread.h>
#include <unistd.h>
#include <malloc.h>
#include <sched.h>
#include <thread>


namespace ion::thread
{

// GetMaxPriorityLevel
int Thread::GetMaxPriority()
{
	return sched_get_priority_max(SCHED_FIFO);
}

// GetMinPriorityLevel
int Thread::GetMinPriority()
{
	return sched_get_priority_min(SCHED_FIFO);
}

// GetPriority
int Thread::GetPriority( pthread_t* thread_ptr )
{
	pthread_t thread;

	if( !thread_ptr )
		thread = pthread_self();
	else
		thread = *thread_ptr;

	struct sched_param schedp;
	int policy = SCHED_FIFO;

	if( pthread_getschedparam(thread, &policy, &schedp) != 0 )
	{
		LogError("Thread::GetPriority() - failed to retrieve thread's priority level");
		return 0;
	}

	return schedp.sched_priority;
}

// SetPriority
bool Thread::SetPriority( int priority, pthread_t* thread_ptr )
{
	pthread_t thread;

	if( !thread_ptr )
		thread = pthread_self();
	else
		thread = *thread_ptr;

	struct sched_param schedp;
	schedp.sched_priority = priority;

	const int result = pthread_setschedparam(thread, SCHED_FIFO, &schedp); //pthread_setschedprio(thread, priority);//

	if( result != 0 )
	{
		LogError("Thread::SetPriority() - failed to set thread's priority level to %i (error=%i %s)", priority, result, strerror(result));
		return false;
	}

	return true;
}

// SetAffinity
bool Thread::SetAffinity( uint32_t cpuID, pthread_t* thread_ptr )
{
	pthread_t thread;
	cpu_set_t cpu_set;

	CPU_ZERO(&cpu_set);
	CPU_SET(cpuID, &cpu_set);

	if( !thread_ptr )
		thread = pthread_self();
	else
		thread = *thread_ptr;

	const int result_set_cpu = pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpu_set);

	if( result_set_cpu != 0 )
	{
		LogError("pthread_setaffinity_np() failed (error=%i)", result_set_cpu);
		return false;
	}

	/*const int result_get_cpu = pthread_getaffinity_np(thread_self, sizeof(cpu_set_t), &cpu_set);

	if( result_get_cpu != 0 )
	{
		printf("pthread_getaffinity_np() failed (error=%i)\n", result_get_cpu);
		return false;
	}

	const int cpu_set_count = CPU_COUNT(&cpu_set);
	printf("cpu_set_count=%i\n", cpu_set_count);*/

	return true;
}

// InitRealtime
void Thread::InitRealtime( size_t preallocation )
{
	// disable paging for the current process
	mlockall(MCL_CURRENT | MCL_FUTURE);				// forgetting munlockall() when done!

	// turn off malloc trimming.
	mallopt(M_TRIM_THRESHOLD, -1);

	// turn off mmap usage.
	mallopt(M_MMAP_MAX, 0);

	unsigned int page_size = sysconf(_SC_PAGESIZE);
	unsigned char * buffer = (unsigned char *)malloc(preallocation);

	// touch each page in this piece of memory to get it mapped into RAM
	for(int i = 0; i < preallocation; i += page_size)
	{
		// each write to this buffer will generate a pagefault.
		// once the pagefault is handled a page will be locked in memory and never
		// given back to the system.
		buffer[i] = 0;
	}
		
	// release the buffer. As glibc is configured such that it never gives back memory to
	// the kernel, the memory allocated above is locked for this process. All malloc() and new()
	// calls come from the memory pool reserved and locked above. Issuing free() and delete()
	// does NOT make this locking undone. So, with this locking mechanism we can build applications
	// that will never run into a major/minor pagefault, even with swapping enabled.
	free(buffer);
}

// Stop
bool Thread::Stop( uint32_t& state, int timeout )
{
	if( state < THREAD_INIT || state >= THREAD_STOPPED )
        return true;

    state = THREAD_STOP;

    if( timeout > 0 ) {
        sleep_ms(timeout);
        if( state != THREAD_STOPPED )
            return false;
    }

	return true;
}

// Yield
void Thread::Yield( unsigned int ms )
{
	sleep_ms(ms);
}

// GetActiveCPU
int Thread::GetActiveCPU()
{
	return sched_getcpu();
}

// GetNumCPU
int Thread::GetNumCPU()
{
	return std::thread::hardware_concurrency();
}

} // namespace ion
