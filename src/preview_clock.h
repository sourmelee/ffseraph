#pragma once
#include <windows.h>
#include <chrono>
#include <stdexcept>

namespace seraph {
class PreviewFrameClock {
public:
    using Clock=std::chrono::steady_clock;
    static constexpr auto period=std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<int,std::ratio<1,30>>(1));

    explicit PreviewFrameClock(Clock::time_point start):next_(start+period) {}
    auto deadline() const {return next_;}
    bool due(Clock::time_point now) {
        if(now<next_)return false;
        // Keep the cadence through ordinary wake-up jitter. After an overrun
        // rebase instead of presenting multiple game frames in a burst.
        next_=(now-next_>=period/2?now:next_)+period;
        return true;
    }

private:
    Clock::time_point next_;
};

template<class Frame> void runPreviewLoop(Frame frame) {
    using namespace std::chrono;
    struct Timer {
        HANDLE handle=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
            TIMER_MODIFY_STATE|SYNCHRONIZE);
        ~Timer(){if(handle)CloseHandle(handle);}
    } timer;
    PreviewFrameClock clock(PreviewFrameClock::Clock::now());
    for(;;) {
        // Bound work from the message queue so repeated input cannot starve the clock.
        MSG msg{};
        for(int i=0;i<64&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i) {
            if(msg.message==WM_QUIT)return;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        const auto now=PreviewFrameClock::Clock::now();
        if(clock.due(now)){frame();continue;}

        const auto remaining=clock.deadline()-now;
        LARGE_INTEGER due{};
        due.QuadPart=-ceil<duration<LONGLONG,std::ratio<1,10000000>>>(remaining).count();
        const bool armed=timer.handle&&SetWaitableTimer(timer.handle,&due,0,nullptr,nullptr,FALSE);
        const DWORD timeout=armed?INFINITE:static_cast<DWORD>(ceil<milliseconds>(remaining).count());
        if(MsgWaitForMultipleObjectsEx(armed?1:0,armed?&timer.handle:nullptr,timeout,
            QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_FAILED)throw std::runtime_error("Preview frame wait failed");
    }
}
}
