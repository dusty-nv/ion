/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_TIMER_H_
#define __ION_TIMER_H_

#include <ion/datetime.h>


namespace ion
{

/**
 * Performance timer that measures the frequency and duration 
 * between events using rolling averages and counts.
 * @ingroup time
 */
class Timer
{
public:
    Timer( bool start=true )
    {
        if( start )
            this->start();
    }

    inline void start()
    {
        time[0] = timestamp();
    }

    inline double end( bool reset=false )
    {
        time[1] = timestamp();
        const double duration = elapsed();

        if( reset )
            this->reset();
        
        return duration;
    }

    inline double elapsed() const
    {
        return (time[1] - time[0]) * NS_TO_SEC;
    }

    inline void reset()
    {
        time[0] = time[1];
    }

    uint64_t time[2];
};

} // namespace ion

#endif