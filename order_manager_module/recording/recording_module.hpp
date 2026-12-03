/**============================================================================
Name        : recording_module.hpp
Created on  : 25.08.2026
Author      : Andrei Tokmakov
Description : Records market events on the recording thread.
============================================================================**/

#pragma once

#include "common/common.hpp"
#include "recorder.hpp"
#include "config/config.hpp"
#include "recording_event.hpp"


namespace trading::recording
{
    class RecordingModule final: public common::Worker<RecordingModule> {
    public:
        RecordingModule(const config::RecordingConfig& recorderConfig,
                        common::Queue<RecordingEvent>& recordingQueue) noexcept;

    private:
        friend struct Worker;
        void run() const;

    private:

        void process(const market_data::MarketEvent& event) const;
        void process(const execution::ExecutionReport& report) const;
        void process(const order_management::OrderRequest& orderRequest) const;

    private:

        std::unique_ptr<IRecorder> recorder;
        common::Queue<RecordingEvent>& recordingQueue;
    };
}
