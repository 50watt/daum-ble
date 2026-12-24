#pragma once
#include <cstdint>
namespace daum {
enum class TrainingPhase : uint8_t { Idle, Running, Paused, Stopped };
enum class TrainingAction : uint8_t { Reject, LocalStart, LocalPause, LocalReset, StartWire, StopWire };
// Keep the Cockpit's counters when attaching to an ongoing workout or resuming.
// A paused bridge does not change resistance; the user must stop pedalling.
inline TrainingAction trainingAction(uint8_t op,uint8_t parameter,TrainingPhase phase,
                                     bool stopped,bool hasProgress) {
    if (op==0x07) {
        if (phase==TrainingPhase::Running || phase==TrainingPhase::Paused ||
            (!stopped || (hasProgress && phase!=TrainingPhase::Stopped)))
            return TrainingAction::LocalStart;
        return TrainingAction::StartWire;
    }
    if (op==0x08 && stopped) {
        if (parameter==2) return TrainingAction::LocalPause;
        if (parameter==1) return TrainingAction::StopWire;
    }
    // A Daum Reset_Device is not a verified FTMS training reset. Never claim
    // counters were cleared by merely stopping the cockpit.
    if (op==0x01 && stopped && !hasProgress) return TrainingAction::LocalReset;
    return TrainingAction::Reject;
}
}
