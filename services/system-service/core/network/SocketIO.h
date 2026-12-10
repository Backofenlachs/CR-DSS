#pragma once

#include "../ParseStatus.h"

#include <functional>
#include <string>

namespace core::network {
    
    enum class ReadResult {
        Complete,   // Header vollständig gelesen
        InvalidData,// Nachricht Syntax falsch
        TooLarge,   // Header überschreited größenlimit
        Closed,     // Client hat die Verbindung vorzeitig geschlossen
        Timeout,    // Der Empfang hat zu lange auf weitere Daten gewartet
        Error,      // Sonstiger Socket-Fehler
    };

    enum class WriteResult {
        Success,    // Alle Bytes wurden erfolgreich an den Socket üergeben.
        Closed,     // Die Verbindung ist nicht mehr zum Schreiben verfügbar.
        Timeout,    // Das Schreiben konnte nicht innerhalb der vorgesehenen Zeit fortgesetzt werden.
        Error       // Ein sonstiger Socket- oder Systemfehler ist aufgetreten.
    };

    using Parser = std::function<ParseStatus(const std::string&)>;

    ReadResult read_data(int client_fd, std::string& data, const Parser& parser);

    WriteResult write_data(int client_fd, const std::string& data);

}