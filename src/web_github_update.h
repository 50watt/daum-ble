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
    const auto st=webControlStatus();
    if (otaUpdating || st.owner || st.busy || (st.fresh && st.pedalling)) {
        portalWeb.send(409,"text/plain; charset=utf-8","Training beenden und Trainings-App trennen.");
        return false;
    }
    return true;
}
void githubUpdateCheck() {
    if (!updateAllowed()) return;
    const String version=remoteVersion();
    if (!version.length()) {
        portalWeb.send(502,"text/plain; charset=utf-8","GitHub nicht erreichbar.");
        return;
    }
    const bool newer=isNewerVersion(version.c_str(),kFirmwareVersion);
    portalWeb.send(200,"text/plain; charset=utf-8",
        newer ? "Neue Version verfügbar: "+version
              : "Kein Update. Veröffentlicht ist "+version+".");
}
// Returns nullptr on success, otherwise the reason. Nothing is activated on error.
const char* downloadFirmware(const String& expectedHash) {
    WiFiClientSecure tls;
    HTTPClient http;
    if (!updateBegin(http,tls,"firmware/firmware.bin")) { http.end(); return "Download fehlgeschlagen."; }
    const int size=http.getSize();
    if (size<=0 || !Update.begin(size,U_FLASH)) { http.end(); return "Firmware-Größe ungültig."; }
    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    mbedtls_sha256_starts_ret(&sha,0);
    WiFiClient* stream=http.getStreamPtr();
    uint8_t buf[1024];
    int done=0;
    const uint32_t started=millis();
    uint32_t lastByte=started;
    while (done<size && uint32_t(millis()-lastByte)<10000 && uint32_t(millis()-started)<120000) {
        const int available=stream->available();
        if (available<=0) { delay(2); continue; }
        const int n=stream->read(buf,min(min(available,int(sizeof(buf))),size-done));
        if (n<=0) continue;
        mbedtls_sha256_update_ret(&sha,buf,n);
        if (Update.write(buf,n)!=size_t(n)) break;
        done+=n;
        lastByte=millis();
    }
    uint8_t digest[32];
    mbedtls_sha256_finish_ret(&sha,digest);
    mbedtls_sha256_free(&sha);
    http.end();
    char hex[65];
    for (int i=0;i<32;++i) snprintf(hex+2*i,3,"%02x",digest[i]);
    if (done!=size || expectedHash!=hex) { Update.abort(); return "Download unvollständig oder Prüfsumme falsch."; }
    return Update.end() ? nullptr : "Firmware-Prüfung fehlgeschlagen.";
}
void githubUpdateInstall() {
    if (!updateAllowed()) return;
    const String version=remoteVersion();
    if (!isNewerVersion(version.c_str(),kFirmwareVersion)) {
        portalWeb.send(409,"text/plain; charset=utf-8","Kein neueres Update gefunden.");
        return;
    }
    // SHA256SUMS lines: 64 hex digits, two spaces, file name.
    const String sums=updateText("firmware/SHA256SUMS");
    const int name=sums.indexOf("  firmware.bin\n");
    if (name<64) {
        portalWeb.send(502,"text/plain; charset=utf-8","Prüfsumme nicht gefunden.");
        return;
    }
    otaUpdating=true;
    stopForWebUpdate();
    const char* error=downloadFirmware(sums.substring(name-64,name));
    if (error) {
        otaUpdating=false;
        resumeAfterWebUpdate();
        portalWeb.send(500,"text/plain; charset=utf-8",error);
        return;
    }
    portalWeb.send(200,"text/plain; charset=utf-8","Version "+version+" installiert. Neustart läuft.");
    delay(300);
    ESP.restart();
}
