#pragma once

// NimBLE encodes controller errors with BLE_HS_ERR_HCI_BASE (0x200).
inline const char* bleDisconnectText(int reason) {
    if (reason < 0x200 || reason > 0x2ff) return "Unbekannter Host- oder Stack-Grund";
    switch (reason - 0x200) {
        case 0x08: return "Verbindungszeitüberschreitung";
        case 0x13: return "Vom entfernten Gerät beendet";
        case 0x14: return "Entferntes Gerät: Ressourcen erschöpft";
        case 0x15: return "Entferntes Gerät ausgeschaltet";
        case 0x16: return "Lokal beendet";
        case 0x22: return "Link-Layer-Antwortzeit überschritten";
        case 0x3d: return "Integritätsprüfung fehlgeschlagen";
        case 0x3e: return "Verbindungsaufbau fehlgeschlagen";
        default: return "Bluetooth-Controllerfehler";
    }
}
