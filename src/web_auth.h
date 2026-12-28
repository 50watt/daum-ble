#pragma once
// Browser login on the station IP only. No password is stored in a cookie.
daum::WebSessions webSessions;
String loginToken;
uint64_t lastLoginFailure=0;
bool loginFailed=false;

bool webLanLocal() {
    return wifiEnabled && WiFi.status()==WL_CONNECTED &&
        portalWeb.client().localIP()==WiFi.localIP() &&
        portalWeb.hostHeader()==WiFi.localIP().toString();
}
uint64_t webSessionNow() { return uint64_t(esp_timer_get_time())/1000; }
bool webSessionToken(char (&token)[daum::WebSessions::tokenSize+1]) {
    const String cookie=portalWeb.header("Cookie");
    return daum::WebSessions::cookieToken(cookie.c_str(),token);
}
bool webSessionAuthorized() {
    char token[daum::WebSessions::tokenSize+1];
    return webSessionToken(token) && webSessions.check(token,webSessionNow(),webPasswordGeneration);
}
bool webLoginAvailable() {
    if (!webLanLocal()) { portalWeb.send(403,"text/plain","Forbidden"); return false; }
    portalWeb.sendHeader("Cache-Control","no-store");
    if (webPassword.length()<8) {
        portalWeb.send(503,"text/plain; charset=utf-8",
            "Web-Passwort einmalig per USB mit web pass <Passwort> setzen.");
        return false;
    }
    return true;
}
void loginPage(int status=200,const char* error="") {
    if (!webLoginAvailable()) return;
    if (!loginToken.length()) loginToken=randomHex(16);
    String page=F(R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark"><title>Daum Connect · Anmeldung</title>
<style>body{font:16px/1.5 system-ui;max-width:25rem;margin:10vh auto;padding:0 1.25rem}
label{display:block;margin:1rem 0 .25rem;font-weight:600}input,button{box-sizing:border-box;width:100%;min-height:44px;padding:10px;font:inherit;border:1px solid #8794a2;border-radius:8px}button{background:#1769d2;color:white;border:0;margin-top:1.5rem;font-weight:600}p{font-size:.9rem}</style></head>
<body><main><h1>Daum Connect</h1><h2>Anmelden</h2>)HTML");
    if (*error) { page+=F("<p role='alert'>"); page+=error; page+=F("</p>"); }
    page+=F(R"HTML(<form method="post" action="/login">
<label for="username">Benutzername (immer daum)</label>
<input id="username" name="username" type="text" autocomplete="username" value="daum" autocapitalize="none" spellcheck="false" required>
<label for="password">Web-Passwort</label>
<input id="password" name="password" type="password" autocomplete="current-password" maxlength="64" required>
)HTML");
    page+=F("<input type='hidden' name='token' value='"); page+=loginToken;
    page+=F("'><button type='submit'>Anmelden</button></form></main></body></html>");
    portalWeb.send(status,"text/html; charset=utf-8",page);
}
void loginSubmit() {
    if (!webLoginAvailable()) return;
    if (!loginToken.length() || portalWeb.arg("token")!=loginToken) {
        loginPage(403,"Anmeldung bitte erneut versuchen."); return;
    }
    const uint64_t now=webSessionNow();
    if (loginFailed && now-lastLoginFailure<1000) {
        loginPage(429,"Bitte kurz warten und erneut versuchen."); return;
    }
    if (portalWeb.arg("username")!="daum" || portalWeb.arg("password")!=webPassword) {
        loginFailed=true; lastLoginFailure=now;
        loginPage(401,"Benutzername oder Passwort falsch."); return;
    }
    loginFailed=false;
    const String token=randomHex(16);
    webSessions.add(token.c_str(),now,webPasswordGeneration);
    // HTTP-only local UI: Secure would prevent Safari sending the cookie over HTTP.
    portalWeb.sendHeader("Set-Cookie","daum_session="+token+"; Path=/; HttpOnly; SameSite=Strict");
    portalWeb.sendHeader("Location","/",true);
    portalWeb.send(303,"text/plain","");
}
void logoutSubmit() {
    if (!webLoginAvailable()) return;
    char token[daum::WebSessions::tokenSize+1];
    if (!webSessionToken(token) || !webSessions.check(token,webSessionNow(),webPasswordGeneration) ||
        !controlToken.length() || portalWeb.arg("token")!=controlToken) {
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    webSessions.remove(token);
    portalWeb.sendHeader("Set-Cookie","daum_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    portalWeb.sendHeader("Location","/login",true);
    portalWeb.send(303,"text/plain","");
}
bool controlAuthorized() {
    if (!webLoginAvailable()) return false;
    if (webSessionAuthorized()) return true;
    const String uri=portalWeb.uri();
    // Existing read-only API clients can still explicitly use HTTP Basic.
    if (portalWeb.method()==HTTP_GET && uri.startsWith("/api/") &&
        portalWeb.authenticate("daum",webPassword.c_str())) return true;
    if (portalWeb.method()==HTTP_GET &&
        (uri=="/" || uri=="/control" || uri=="/config" || uri=="/fitness")) {
        portalWeb.sendHeader("Location","/login",true);
        portalWeb.send(303,"text/plain","");
    } else portalWeb.send(401,"text/plain; charset=utf-8","Bitte erneut anmelden.");
    return false;
}
