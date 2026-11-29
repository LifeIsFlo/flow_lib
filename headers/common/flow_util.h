#pragma once
#include <chrono>
#include <flow_io.h>
#include <string>
#include <vector>

namespace flow::util
{
    void string_split(std::string_view in, std::vector<std::string_view>& out, char sep);

    template <float div, typename DT>
    struct StageTimer
    {
        const char* name;

        explicit StageTimer(const char* name) : name(name) {}

    private:
        std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
        std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();

        double worstTime = 0;
        int worstTimeFramePoint = 0;
        double totalTime = 0;
        int frameNum = 0;

    public:
        void start()
        {
            t0 = std::chrono::steady_clock::now();
        }

        float stop()
        {
            t1 = std::chrono::steady_clock::now();
            auto us = std::chrono::duration_cast<DT>(t1 - t0).count();
            auto dur = static_cast<double>(us) / div;

            if (dur > worstTime )
            {
                worstTime = dur;
                worstTimeFramePoint = frameNum;
            }

            totalTime += dur;

            frameNum++;
            return dur;
        }

        float average()
        {
            auto avg = totalTime / frameNum;

            flow::io::Console::WriteLine(std::string(name) + ": " + std::to_string(avg) + " avg");
            flow::io::Console::WriteLine(std::string(name) + ": " + std::to_string(worstTime) + " worst time");
            flow::io::Console::WriteLine(std::string(name) + ": " + std::to_string(worstTimeFramePoint) + " worst time frame index");
            flow::io::Console::WriteLine(std::string(name) + ": " + std::to_string(frameNum) + " frames timed");

            return avg;
        }
    };
}
