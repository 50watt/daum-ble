#pragma once
// Internal module included within the application namespace.
void serviceFtms() {
    if (bleUpdateLock.load() || otaUpdating || dongleRestartPending) return;
    FtEvent e{};
    if (personTestBusy()) {
        // Drain callbacks which raced the switch, even during RS232 readback.
        if (xQueueReceive(ftQueue,&e,0)==pdTRUE)
            ftReply(e.handle,e.length ? e.bytes[0] : 0,ftms::NotPermitted);
        return;
    }
    if (!serialReady()) return;
    if (xQueueReceive(ftQueue,&e,0)==pdTRUE) {
        const uint8_t op=e.length ? e.bytes[0] : 0;
        if (e.personEpoch!=ftPersonEpoch.load()) { ftReply(e.handle,op,ftms::NotPermitted); return; }
        ftms::Command cmd{};
        ftTrace.requestedW=op==5 && e.length==3 ? ftms::s16(e.bytes+1) : -1;
        ftTrace.add(millis()/1000,0,op,ftTrace.requestedW);
        const auto result=ftms::parse(e.bytes,e.length,cmd,effectiveTrainingMaxPower());
        if (fitnessQueued>=0 || fitnessStartBusy() || settingBusy() ||
            queuedProgram>=0 || requestedProgram>=0) { ftReply(e.handle,op,ftms::NotPermitted); return; }
        if (result!=ftms::Success) { ftReply(e.handle,op,result); return; }
        if (op==0) {
            if (nativeSlopeBlocked || !controlEnabled || !writeCapable() || !freshRunData() || !ftms::controlProgram(latest.program) ||
                fitnessStartBusy() || diagnosticBusy || settingBusy() || queuedProgram>=0 || requestedProgram>=0 ||
                (owner>=0 && owner!=e.handle)) ftReply(e.handle,op,ftms::NotPermitted);
            else { owner=e.handle; ftReply(e.handle,op,ftms::Success); }
            return;
        }
        if (nativeSlopeBlocked || settingBusy() || !controlEnabled || owner!=e.handle) {
            ftReply(e.handle,op,ftms::NotPermitted); return;
        }
        if (!writeCapable() || !freshRunData() || !ftms::controlProgram(latest.program)) {
            ftReply(e.handle,op,ftms::Failed); return;
        }
        if (op==0x06) {
            if (latest.program!=47 || !daum::stationary(latest) || latest.person<1 ||
                latest.person>daum::maxPerson || diagnosticBusy ||
                (webTemporaryLimitPulse()>0 && cmd.pulse>webTemporaryLimitPulse())) {
                ftReply(e.handle,op,ftms::NotPermitted); return;
            }
        } else if (latest.program!=0) {
            ftReply(e.handle,op,ftms::NotPermitted); return;
        }
        if (op==0x07 || op==0x08 || op==0x01) {
            using daum::TrainingAction;
            const bool progress=latest.elapsedSeconds || latest.distanceDeciKm || latest.energy100J;
            const uint8_t parameter=op==0x08 ? e.bytes[1] : 0;
            switch (daum::trainingAction(op,parameter,trainingPhase,daum::stationary(latest),progress)) {
                case TrainingAction::Reject: ftReply(e.handle,op,ftms::Failed); return;
                case TrainingAction::LocalStart:
                    trainingPhase=daum::TrainingPhase::Running;
                    ftStatus(0x04); ftTraining(0x0d); ftReply(e.handle,op,ftms::Success); return;
                case TrainingAction::LocalPause: {
                    trainingPhase=daum::TrainingPhase::Paused;
                    // Stop bridge-driven load changes, not the physical cockpit.
                    simulation=false; lastSimPower=-1;
                    const uint8_t pause=2;
                    ftStatus(0x02,&pause,1); ftTraining(1); ftReply(e.handle,op,ftms::Success); return;
                }
                case TrainingAction::LocalReset:
                    simulation=false; lastSimPower=-1; owner=-1;
                    trainingPhase=daum::TrainingPhase::Idle;
                    ftStatus(0x01); ftTraining(1); ftReply(e.handle,op,ftms::Success); return;
                case TrainingAction::StartWire: case TrainingAction::StopWire: break;
            }
        } else if (trainingPhase==daum::TrainingPhase::Paused ||
                   trainingPhase==daum::TrainingPhase::Stopped) {
            ftReply(e.handle,op,ftms::NotPermitted); return;
        }
        if (op==0x11) {
            if (!latest.valid(InvalidSpeed)) { ftReply(e.handle,op,ftms::Failed); return; }
            cmd.power=ftms::simulatedPower(cmd.sim,latest.pedalling ? lastSpeed : 0,
                trainingProfile.systemMassKg(),effectiveTrainingMaxPower());
        }
        job={}; job.op=op; job.handle=e.handle; job.cmd=cmd;
        job.wire[0]=(op==0x07 ? 0x21 : (op==0x08 ? 0x22 : (op==0x06 ? 0x52 : 0x51)));
        job.wire[1]=address;
        job.size=2;
        if (job.wire[0]==0x51) { job.wire[2]=cmd.power/daum::powerStepW; job.size=3; }
        if (op==0x06) { job.wire[2]=cmd.pulse; job.size=3; }
        sendControlJob();
        return;
    }
    if (!fitnessStartBusy() && fitnessQueued<0 && !diagnosticBusy && queuedProgram<0 && requestedProgram<0 &&
        !nativeSlopeBlocked && writeCapable() && controlEnabled && owner>=0 && simulation && freshRunData() &&
        latest.program==0 && latest.pedalling && latest.valid(InvalidSpeed) && trainingPhase!=daum::TrainingPhase::Paused &&
        trainingPhase!=daum::TrainingPhase::Stopped && !settingBusy()) {
        const int watts=ftms::simulatedPower(simParams,lastSpeed,trainingProfile.systemMassKg(),effectiveTrainingMaxPower());
        if (watts!=lastSimPower) {
            job={}; job.internal=true; job.cmd.power=watts;
            job.wire[0]=0x51; job.wire[1]=address; job.wire[2]=watts/daum::powerStepW; job.size=3;
            sendControlJob();
        }
    }
}
