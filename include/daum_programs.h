#pragma once
#include "daum_limits.h"
#include <cstdint>

// Names and short descriptions based on the 8008 TRS manual and RS232 specification.
// A catalogue entry does not imply that the cockpit has enabled the program.
struct DaumProgram { const char* name; const char* description; };
inline DaumProgram daumProgram(unsigned n) {
    static const DaumProgram programs[] = {
        {"Manuell", "Freies Training mit einstellbarer Wattleistung."},
        {"WHO Leistungstest", "Stufentest mit 25-W-Schritten."},
        {"BAL Leistungstest", "Stufentest mit 50-W-Schritten."},
        {"Intervall Low", "Leichte wechselnde Wattbelastung."},
        {"Intervall Mid", "Mittlere wechselnde Wattbelastung."},
        {"Intervall High", "Hohe wechselnde Wattbelastung."},
        {"Pyramide Low", "Leichte stufenweise steigende und fallende Last."},
        {"Pyramide Mid", "Mittlere stufenweise steigende und fallende Last."},
        {"Pyramide High", "Hohe stufenweise steigende und fallende Last."},
        {"The Alpes", "Wattprofil mit Bergbelastungen."},
        {"Matterhorn", "Anspruchsvolles Wattprofil mit Bergen."},
        {"Mount Everest", "Langes, anspruchsvolles Bergprofil."},
        {"Active Profi Lady", "Festes Wattprofil Active Profi Lady."},
        {"Active Sport Lady", "Festes Wattprofil Active Sport Lady."},
        {"Beginners Training 1", "Einsteigerprofil, erste Stufe."},
        {"Beginners Training 2", "Einsteigerprofil, zweite Stufe."},
        {"Body Watching 1", "Wattprofil Body Watching 1."},
        {"Body Watching 2", "Längeres Wattprofil Body Watching 2."},
        {"Short 1", "Kurzes Wattprogramm, Stufe 1."},
        {"Short 2", "Kurzes Wattprogramm, Stufe 2."},
        {"Fahrtspiel leicht", "Wechselnde Belastung nach festem Profil."},
        {"Fahrtspiel mittel", "Längeres Fahrtspiel mit mittlerer Belastung."},
        {"Fahrtspiel schwer", "Langes Fahrtspiel mit hoher Belastung."},
        {"Tempotraining leicht", "Leichtes Tempotraining für eine Vierermannschaft."},
        {"Tempotraining mittel", "Mittleres Tempotraining für eine Vierermannschaft."},
        {"Tempotraining schwer", "Schweres Tempotraining für eine Vierermannschaft."},
        {"Ausdauer I", "Leichtes Ausdauerprofil."},
        {"Ausdauer II", "Mittleres Ausdauerprofil."},
        {"Ausdauer III", "Schweres Ausdauerprofil."},
        {"Präventives Kurzprogramm", "Kurzes pulsgesteuertes Programm."},
        {"Optimalprogramm", "Mittleres pulsgesteuertes Programm."},
        {"Grundlagenausdauer", "Langes pulsgesteuertes Ausdauertraining."},
        {"Grundlagenausdauer mit Spitzen", "Pulsgesteuertes Profil mit Belastungsspitzen."},
        {"Intervall Grundlagenausdauer", "Pulsgesteuertes Intervallprogramm für die Grundlagenausdauer."},
        {"Intervall mittel 60", "Pulsintervall mit mittlerem Belastungsniveau, 60 Minuten."},
        {"Intervall hoch 70", "Pulsintervall mit hohem Belastungsniveau, 70 Minuten."},
        {"Pulsgesteuerter Stufentest", "Belastungstest mit Stufen."},
        {"Senior I", "Grundlagenausdauer mit Belastungsspitzen und niedriger Herzfrequenz."},
        {"Senior II", "Längeres pulsgesteuertes Profil."},
        {"Hawaii", "Wettkampfstrecke Hawaii."},
        {"Roth", "Wettkampfstrecke Roth."},
        {"Lanzarote", "Wettkampfstrecke Lanzarote."},
        {"Cool Down leicht", "Leichtes Abkühlprogramm."},
        {"Cool Down mittel", "Mittleres Abkühlprogramm."},
        {"Cool Down schwer", "Längeres Abkühlprogramm."},
        {"Conconi 1", "Conconi-Belastungstest, Variante 1."},
        {"Conconi 2", "Conconi-Belastungstest, Variante 2."},
        {"Cardio", "Pulsabhängige Belastungssteuerung."},
        {"RPM konstant", "Drehzahlgesteuertes Programm."},
        {"Steigung", "Drehzahlabhängiges Steigungsprogramm."},
        {"Drehzahlprogramm 15", "Drehzahlgesteuertes Festprogramm."},
        {"Drehzahlprogramm 19", "Drehzahlgesteuertes Festprogramm."}
    };
    if (n < sizeof(programs)/sizeof(programs[0])) return programs[n];
    if (n >= 52 && n <= 72) {
        static const char* stages[] = {
            "Tour de France, Etappe 1", "Tour de France, Etappe 2", "Tour de France, Etappe 3",
            "Tour de France, Etappe 4", "Tour de France, Etappe 5", "Tour de France, Etappe 6",
            "Tour de France, Etappe 7", "Tour de France, Etappe 8", "Tour de France, Etappe 9",
            "Tour de France, Etappe 10", "Tour de France, Etappe 11", "Tour de France, Etappe 12",
            "Tour de France, Etappe 13", "Tour de France, Etappe 14", "Tour de France, Etappe 15",
            "Tour de France, Etappe 16", "Tour de France, Etappe 17", "Tour de France, Etappe 18",
            "Tour de France, Etappe 19", "Tour de France, Etappe 20", "Tour de France, Etappe 21"
        };
        return {stages[n-52], "Streckenprofil der Tour de France 1997."};
    }
    switch (n) {
        case 73: return {"Therapie LT", "Therapieprogramm für geeignete Cockpits."};
        case 77: return {"Individual Watt", "Individuell gespeichertes Wattprofil."};
        case 78: return {"Individual Puls", "Individuell gespeichertes Pulsprofil."};
        case 79: return {"Individual Geschwindigkeit", "Individuell gespeichertes Geschwindigkeitsprofil."};
        default: return {"Nicht dokumentiert", "Für diese Nummer ist kein Profil dokumentiert."};
    }
}
inline bool selectableDaumProgram(unsigned n) {
    return n <= daum::maxProgram && !(n >= 74 && n <= 76);
}

// Cockpit abbreviations from the 8008 TRS manual, page 25.
// Several programs share a category symbol. The RS232 number remains unique.
inline const char* daumProgramMark(unsigned n) {
    if (n==0) return "0";
    if (n>=20 && n<=28) return "r";
    if (n>=29 && n<=38) return "P";
    if (n>=42 && n<=44) return "C";
    if (n==45 || n==46) return "E";
    if (n==47) return "C";
    if (n==48) return "A";
    if (n==49) return "L";
    if (n>=52 && n<=72) return "F";
    if (n==77) return "IL";
    if (n==78) return "IP";
    if (n==79) return "Ir";
    return "";
}

// Presentation categories only; this does not change selectable programs or write permissions.
enum class DaumProgramGroup : uint8_t { Manual, Pulse, Power, Cadence, Tour, Test, Individual, Other, Count };
inline DaumProgramGroup daumProgramGroup(unsigned n) {
    if (n==0) return DaumProgramGroup::Manual;
    if (n==1 || n==2 || n==36 || n==45 || n==46) return DaumProgramGroup::Test;
    if ((n>=29 && n<=38) || n==47) return DaumProgramGroup::Pulse;
    if ((n>=3 && n<=28) || (n>=42 && n<=44)) return DaumProgramGroup::Power;
    if (n>=48 && n<=51) return DaumProgramGroup::Cadence;
    if ((n>=39 && n<=41) || (n>=52 && n<=72)) return DaumProgramGroup::Tour;
    if (n>=77 && n<=79) return DaumProgramGroup::Individual;
    return DaumProgramGroup::Other;
}
inline const char* daumProgramGroupLabel(DaumProgramGroup group) {
    switch (group) {
        case DaumProgramGroup::Manual: return "Manuell";
        case DaumProgramGroup::Pulse: return "Pulsprogramme";
        case DaumProgramGroup::Power: return "Wattprogramme";
        case DaumProgramGroup::Cadence: return "Drehzahl und Steigung";
        case DaumProgramGroup::Tour: return "Touren";
        case DaumProgramGroup::Test: return "Leistungstests";
        case DaumProgramGroup::Individual: return "Individuelle Programme";
        default: return "Weitere Programme";
    }
}
inline const char* daumProgramFocus(unsigned n) {
    if ((n>=29 && n<=38) || n==47 || n==78) return "pulse";
    if (n==48 || n==50 || n==51) return "rpm";
    if (n==49 || n==79) return "speed";
    return "watts";
}
