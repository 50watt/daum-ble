#pragma once
// Local labels only. The cockpit
// protocol has no name field. Included within the portal namespace.
String personNames[4];
bool profilesLoaded=false;
void loadProfiles() {
    if (profilesLoaded) return;
    profilesLoaded=true;
    Preferences prefs;
    if (!prefs.begin("daum-profiles",true)) return;
    for (unsigned i=0;i<4;++i) {
        const String suffix=String(i+1);
        personNames[i]=prefs.getString(("name"+suffix).c_str(),"");

    }
    prefs.end();
}
bool savePersonName(unsigned slot, const String& name) {
    if (slot<1 || slot>4 || name.length()>32) return false;
    for (size_t i=0;i<name.length();++i)
        if (uint8_t(name[i])<32 || uint8_t(name[i])==127) return false;
    loadProfiles();
    Preferences prefs;
    if (!prefs.begin("daum-profiles",false)) return false;
    const String key="name"+String(slot);
    const bool ok=name.length() ? prefs.putString(key.c_str(),name)>0 :
        (!prefs.isKey(key.c_str()) || prefs.remove(key.c_str()));
    prefs.end();
    if (ok) personNames[slot-1]=name;
    return ok;
}
String htmlEscape(const String& input) {
    String out;
    for (size_t i=0;i<input.length();++i) {
        switch (input[i]) {
            case '&': out+="&amp;"; break;
            case '<': out+="&lt;"; break;
            case '>': out+="&gt;"; break;
            case '"': out+="&quot;"; break;
            case '\'': out+="&#39;"; break;
            default: out+=input[i];
        }
    }
    return out;
}
bool parseUnsignedArg(const char* key, unsigned& result, unsigned maxValue) {
    if (!portalWeb.hasArg(key)) return false;
    const String value=portalWeb.arg(key);
    if (!value.length() || value.length()>4) return false;
    unsigned n=0;
    for (size_t i=0;i<value.length();++i) {
        if (value[i]<'0' || value[i]>'9') return false;
        n=n*10+unsigned(value[i]-'0');
    }
    if (n>maxValue) return false;
    result=n; return true;
}
