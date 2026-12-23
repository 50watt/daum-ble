#pragma once
// Internal module included within the application namespace.
void serviceFtms() {
    if (pending != Request::None || uint32_t(millis()-lastWire)<kPacketGapMs) return;
    FtEvent e{};
    if (xQueueReceive(ftQueue,&e,0)==pdTRUE) {
        const uint8_t op=e.length ? e.bytes[0] : 0;
        ftms::Command cmd{};
        const auto result=ftms::parse(e.bytes,e.length,cmd);
        if (result != ftms::Success) { ftReply(e.handle,op,result); return; }
        if (op==0) {
            if (!controlEnabled || !freshRunData() || latest.program!=0 ||
                diagnosticBusy || settingCount || queuedProgram>=0 || requestedProgram>=0 ||
                (owner>=0 && owner!=e.handle)) ftReply(e.handle,op,ftms::NotPermitted);
            else { owner=e.handle; ftReply(e.handle,op,ftms::Success); }
            return;
        }
        if (settingCount || !controlEnabled || owner!=e.handle) { ftReply(e.handle,op,ftms::NotPermitted); return; }
        if (!active || !lastData || uint32_t(millis()-lastData)>3000 || latest.program!=0) {
            ftReply(e.handle,op,ftms::Failed); return;
        }
        // The Daum can stop a program only when the user has stopped pedalling.
        if ((op==0x08 || op==0x01) && latest.pedalling) {
            ftReply(e.handle,op,ftms::Failed); return;
        }
        if (op==0x08) cmd.power=e.bytes[1];
        if (op==0x11) cmd.power=ftms::simulatedPower(cmd.sim,latest.pedalling ? lastSpeed : 0);
        job={}; job.op=op; job.handle=e.handle; job.cmd=cmd;
        job.wire[0]=(op==0x07 ? 0x21 : (op==0x08 || op==0x01 ? 0x22 : 0x51));
        job.wire[1]=address;
        job.size=2;
        if (job.wire[0]==0x51) { job.wire[2]=cmd.power/5; job.size=3; }
        sendControlJob();
        return;
    }
    if (controlEnabled && owner>=0 && simulation && active && lastData &&
        uint32_t(millis()-lastData)<=3000 && latest.program==0 && latest.pedalling) {
        const int watts=ftms::simulatedPower(simParams,lastSpeed);
        if (watts!=lastSimPower) {
            job={}; job.internal=true; job.cmd.power=watts;
            job.wire[0]=0x51; job.wire[1]=address; job.wire[2]=watts/5; job.size=3;
            sendControlJob();
        }
    }
}

