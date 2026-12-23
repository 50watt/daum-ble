#pragma once
// Local labels and explicitly entered Set_Person parameters. The cockpit
// protocol has no name field. Included within the portal namespace.
String personNames[4];
daum::Profile personProfiles[4]{};
bool personProfileValid[4]{}, profilesLoaded=false;
void loadProfiles() {
    if (profilesLoaded) return;
    profilesLoaded=true;
    Preferences prefs;
    if (!prefs.begin("daum-profiles",true)) return;
    for (unsigned i=0;i<4;++i) {
        const String suffix=String(i+1);
        personNames[i]=prefs.getString(("name"+suffix).c_str(),"");
        daum::Profile p{};
        const String key="profile"+suffix;
        if (prefs.getBytesLength(key.c_str())==sizeof(p) &&
            prefs.getBytes(key.c_str(),&p,sizeof(p))==sizeof(p) && daum::validProfile(p)) {
            personProfiles[i]=p; personProfileValid[i]=true;
        }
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
bool savePersonProfile(unsigned slot, const daum::Profile& profile) {
    if (slot<1 || slot>4 || !daum::validProfile(profile)) return false;
    loadProfiles();
    Preferences prefs;
    if (!prefs.begin("daum-profiles",false)) return false;
    const String key="profile"+String(slot);
    const bool ok=prefs.putBytes(key.c_str(),&profile,sizeof(profile))==sizeof(profile);
    prefs.end();
    if (ok) { personProfiles[slot-1]=profile; personProfileValid[slot-1]=true; }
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
