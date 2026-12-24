#pragma once
// Local NVS records, one per cockpit person (including guest).
daum::FitnessProfile fitnessProfiles[daum::maxPerson+1]{};
bool fitnessProfilesLoaded=false;
void loadFitnessProfiles() {
    if (fitnessProfilesLoaded) return;
    fitnessProfilesLoaded=true;
    Preferences prefs;
    if (!prefs.begin("daum-fitness",true)) return;
    for (unsigned i=0;i<=daum::maxPerson;++i) {
        const String key="p"+String(i);
        daum::FitnessProfile p{};
        if (prefs.getBytesLength(key.c_str())==sizeof(p) &&
            prefs.getBytes(key.c_str(),&p,sizeof(p))==sizeof(p) && daum::validFitnessProfile(p))
            fitnessProfiles[i]=p;
    }
    prefs.end();
}
bool saveFitnessProfile(unsigned slot,const daum::FitnessProfile& profile) {
    if (slot>daum::maxPerson || !daum::validFitnessProfile(profile)) return false;
    loadFitnessProfiles();
    Preferences prefs;
    if (!prefs.begin("daum-fitness",false)) return false;
    const String key="p"+String(slot);
    const bool ok=prefs.putBytes(key.c_str(),&profile,sizeof(profile))==sizeof(profile);
    prefs.end();
    if (ok) fitnessProfiles[slot]=profile;
    return ok;
}
