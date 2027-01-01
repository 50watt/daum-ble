#pragma once
// Internal module included within the application namespace.
// Update from the GitHub Pages release that CI publishes from main.
constexpr char kUpdateBase[] = "https://50watt.github.io/daum-ble/";

bool updateBegin(HTTPClient& http, WiFiClientSecure& tls, const char* path) {
    tls.setCACert(kUpdateRootCas);
    http.useHTTP10(true);
    http.setConnectTimeout(8000);
    http.setTimeout(8000);
    if (!http.begin(tls, String(kUpdateBase)+path)) return false;
    const int code=http.GET();
    Serial.printf("Update GET %s: %d\n", path, code);
    return code==HTTP_CODE_OK;
}
String updateText(const char* path) {
    WiFiClientSecure tls;
    HTTPClient http;
    String body;
    if (updateBegin(http,tls,path) && http.getSize()>0 && http.getSize()<2048) body=http.getString();
    http.end();
    return body;
}
String remoteVersion() {
    const String json=updateText("build.json");
    const int key=json.indexOf("\"version\"");
    const int colon=key<0 ? -1 : json.indexOf(':',key);
    const int from=colon<0 ? -1 : json.indexOf('"',colon);
    const int to=from<0 ? -1 : json.indexOf('"',from+1);
    return to<0 || to-from>17 ? String() : json.substring(from+1,to);
}
// The request must be authorized and the ergometer idle: downloads block the loop.
bool updateAllowed() {
    if (!controlAuthorized()) return false;
    if (!webUploadAuthorized()) {
        portalWeb.send(403,"text/plain; charset=utf-8","Ungültige Anmeldung oder CSRF-Token.");
        return false;
    }
    // Do not block RS232 polling while a BLE client may be training.
    const auto block=daum::firmwareUpdateBlock(webUpdateGate());
    if (block!=daum::UpdateBlock::None) {
        portalWeb.send(409,"text/plain; charset=utf-8",webUpdateBlockMessage(block));
        return false;
    }
    return true;
}
void webUpdatePrepare() {
    if (!controlAuthorized()) return;
    if (!webUploadAuthorized()) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    if (!prepareWebUpdate()) {
        portalWeb.send(409,"text/plain; charset=utf-8",webUpdateBlockMessage(daum::firmwareUpdateBlock(webUpdateGate())));
        return;
    }
    portalWeb.send(200,"text/plain; charset=utf-8","Steuerung freigegeben. Bluetooth pausiert bis zur Installation (maximal 30 Sekunden ohne Installation).");
}
void webUpdateCancel() {
    if (!controlAuthorized()) return;
    if (!webUploadAuthorized()) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    if (otaUpdating) { portalWeb.send(409,"text/plain; charset=utf-8","Firmware-Update läuft bereits."); return; }
    cancelWebUpdatePreparation();
    portalWeb.send(200,"text/plain; charset=utf-8","Update-Vorbereitung beendet. Bluetooth wieder verfügbar.");
}
// Keep the legacy plain-text response for old browser tabs. New clients opt in
// to one chunked NDJSON response. This does not start another WebServer request.
void updateProgressLine(const String& body) {
    if (portalWeb.client().connected()) portalWeb.sendContent(body+"\n");
}
void updateProgressPhase(const char* phase) {
    updateProgressLine(String("{\"phase\":")+jsonString(phase)+"}");
}
void updateProgressBytes(int written,int total) {
    String body=F("{\"phase\":\"download\",\"written\":");
    body+=String(written);
    body+=F(",\"total\":");
    body+=String(total);
    body+="}";
    updateProgressLine(body);
}
void finishUpdateProgress(const char* phase,const String& message,const String& version) {
    String body=F("{\"phase\":");
    body+=jsonString(phase);
    body+=F(",\"message\":");
    body+=jsonString(message);
    body+=F(",\"version\":");
    body+=jsonString(version);
    body+="}";
    updateProgressLine(body);
    if (portalWeb.client().connected()) portalWeb.sendContent("");
}
// Returns nullptr on success, otherwise the reason. Nothing is activated on error.
const char* downloadFirmware(const String& path,const String& expectedHash,bool progress) {
    WiFiClientSecure tls;
    HTTPClient http;
    if (!updateBegin(http,tls,path.c_str())) { http.end(); return "Download fehlgeschlagen."; }
    const int size=http.getSize();
    if (size<=0 || !Update.begin(size,U_FLASH)) { http.end(); return "Firmware-Größe ungültig."; }
    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    if (mbedtls_sha256_starts_ret(&sha,0)!=0) {
        mbedtls_sha256_free(&sha); Update.abort(); http.end(); return "SHA-256 Initialisierung fehlgeschlagen.";
    }
    WiFiClient* stream=http.getStreamPtr();
    uint8_t buf[1024];
    int done=0;
    if (progress) updateProgressBytes(0,size);
    const uint32_t started=millis();
    uint32_t lastProgress=started;
    uint32_t lastByte=started;
    while (done<size && uint32_t(millis()-lastByte)<10000 && uint32_t(millis()-started)<120000) {
        const int available=stream->available();
        if (available<=0) { delay(2); continue; }
        const int n=stream->read(buf,min(min(available,int(sizeof(buf))),size-done));
        if (n<=0) continue;
        if (mbedtls_sha256_update_ret(&sha,buf,n)!=0) break;
        if (Update.write(buf,n)!=size_t(n)) break;
        done+=n;
        lastByte=millis();
        if (progress && (done==size || uint32_t(lastByte-lastProgress)>=350)) {
            updateProgressBytes(done,size);
            lastProgress=lastByte;
        }
    }
    if (progress && done==size) updateProgressPhase("verifying");
    uint8_t digest[32];
    const bool hashOk=mbedtls_sha256_finish_ret(&sha,digest)==0;
    mbedtls_sha256_free(&sha);
    http.end();
    char hex[65];
    if (!hashOk) { Update.abort(); return "SHA-256 Prüfung fehlgeschlagen."; }
    for (int i=0;i<32;++i) snprintf(hex+2*i,3,"%02x",digest[i]);
    if (done!=size || expectedHash!=hex) { Update.abort(); return "Download unvollständig oder Prüfsumme falsch."; }
    if (Update.end()) return nullptr;
    Update.abort();
    return "Firmware-Prüfung fehlgeschlagen.";
}
void githubUpdateInstall() {
    if (!updateAllowed()) return;
    const bool downgrade=portalWeb.arg("downgrade")=="1";
    const String requested=portalWeb.arg("version");
    const String version=downgrade ? requested : remoteVersion();
    if (!validReleaseVersion(version.c_str()) ||
        (!downgrade && (!isNewerVersion(version.c_str(),kFirmwareVersion) ||
                        (requested.length() && requested!=version))) ||
        (downgrade && !isNewerVersion(kFirmwareVersion,version.c_str()))) {
        portalWeb.send(409,"text/plain; charset=utf-8","Firmware-Version ungültig oder nicht verfügbar. Bitte Versionen erneut laden.");
        return;
    }
    // Never use arbitrary URLs from the client. The allowlist only publishes
    // rollback markers for hardware/layout/settings-compatible releases.
    const String base=String("versions/")+version+"/";
    if (downgrade && updateText((base+"rollback.txt").c_str())!=version+"\nnvs1-min-spiffs\n") {
        portalWeb.send(409,"text/plain; charset=utf-8","Diese ältere Version ist nicht für einen Rollback freigegeben.");
        return;
    }
    // Checksum and firmware use the same immutable version path, avoiding
    // races with a newly published latest version.
    const String sums=updateText((base+"firmware/SHA256SUMS").c_str());
    const int name=sums.indexOf("  firmware.bin\n");
    if (name<64) {
        portalWeb.send(502,"text/plain; charset=utf-8","Prüfsumme nicht gefunden.");
        return;
    }
    // Validate the checksum before stopping polling or opening the flash writer.
    const String hash=sums.substring(name-64,name);
    for (size_t i=0;i<hash.length();++i) {
        const char c=hash[i];
        if (!((c>='0' && c<='9') || (c>='a' && c<='f'))) {
            portalWeb.send(502,"text/plain; charset=utf-8","Prüfsumme ungültig."); return;
        }
    }
    if (!updateAllowed()) return;
    otaUpdating=true;
    stopForWebUpdate();
    const bool progress=portalWeb.hasArg("progress") && portalWeb.arg("progress")=="1";
    if (progress) {
        portalWeb.sendHeader("Cache-Control","no-store");
        portalWeb.setContentLength(CONTENT_LENGTH_UNKNOWN);
        portalWeb.send(200,"application/x-ndjson","");
        updateProgressLine(String("{\"phase\":\"start\",\"version\":")+jsonString(version)+"}");
    }
    const char* error=downloadFirmware(base+"firmware/firmware.bin",hash,progress);
    if (error) {
        otaUpdating=false;
        resumeAfterWebUpdate();
        if (progress) finishUpdateProgress("error",error,version);
        else portalWeb.send(500,"text/plain; charset=utf-8",error);
        return;
    }
    if (progress) finishUpdateProgress("restarting","Firmware geprüft. Neustart läuft.",version);
    else portalWeb.send(200,"text/plain; charset=utf-8","Version "+version+" installiert. Neustart läuft.");
    delay(300);
    ESP.restart();
}
