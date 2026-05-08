/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
 
#include <ion/thread.h>
#include <ion/logging.h>

#include <unistd.h>
#include <malloc.h>
#include <sched.h>
#include <string.h>
#include <sys/mman.h>


namespace ion
{

// constructor
Thread::Thread()
{
	mThreadStarted = false;
}


// destructor
Thread::~Thread()
{
	Stop();
}


// Run
void Thread::Run()
{
	LogError("Unimplemented Thread::Run() -- please provide your own Run() function or entry point");
}


// DefaultEntry
void* Thread::DefaultEntry( void* param )
{
	// the Thread object is contained in the param
	Thread* thread = (Thread*)param;
	
	// call the virtual Run() function
	thread->Run();

	// now that the thread has exited, make sure the object knows
	thread->mThreadStarted = false;
	return 0;
}


// Start
bool Thread::Start()
{
	return Start(&Thread::DefaultEntry, this);
}


// Start
bool Thread::Start( ThreadEntry entry, void* user_param )
{
	// make sure this thread object hasn't already been started
	if( mThreadStarted )
	{
		LogError("Thread already initialized");
		return false;
	}

	// pthread_attr_setstacksize(&attr, PTHREAD_STACK_MIN + THREAD_STACK_SIZE);

	if( pthread_create(&mThreadID, NULL, entry, user_param) != 0 )
	{
		LogError("Thread::Start() failed to create pthread");
		return false;
	}

	mThreadStarted = true;
	return true;
}


// Stop
void Thread::Stop( bool wait )
{
	if( !mThreadStarted )
		return;
	
	if( wait )
		pthread_join(mThreadID, NULL);
	
	mThreadStarted = false;
}

	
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


static int THREAD_STACK_SIZE = 200 * 1024;
static int PREALLOC_SIZE     = 200 * 1024 * 1024;

// InitRealtime
void Thread::InitRealtime()
{
	// disable paging for the current process
	mlockall(MCL_CURRENT | MCL_FUTURE);				// forgetting munlockall() when done!

	// turn off malloc trimming.
	mallopt(M_TRIM_THRESHOLD, -1);

	// turn off mmap usage.
	mallopt(M_MMAP_MAX, 0);

	unsigned int page_size = sysconf(_SC_PAGESIZE);
	unsigned char * buffer = (unsigned char *)malloc(PREALLOC_SIZE);

	// touch each page in this piece of memory to get it mapped into RAM
	for(int i = 0; i < PREALLOC_SIZE; i += page_size)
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


// Yield
void Thread::Yield( unsigned int ms )
{
	ion::sleep_ms(ms);
}


// SetAffinity
bool Thread::SetAffinity( unsigned int cpuID, pthread_t* thread_ptr )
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


// GetCPU
int Thread::GetCPU()
{
	return sched_getcpu();
}

} // namespace ion
