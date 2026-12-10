// Verify serial localization preserves numeric values, framing and nested status text.
#include <cassert>
#include <iostream>
#include "../../src/i18n.h"
int main() {
  const char* response[] = {"no BCU response", "nessuna risposta BCU", "aucune réponse BCU", "keine BCU-Antwort", "sin respuesta de la BCU"};
  const char* retry[] = {"Attempt 2 of 6", "Tentativo 2 di 6", "Essai 2 sur 6", "Versuch 2 von 6", "Intento 2 de 6"};
  const char* rejected[] = {
    "BCU 27 02 rejected (NRC 35); no automatic retry",
    "BCU 27 02 rifiutata (NRC 35); nessun nuovo tentativo automatico",
    "BCU 27 02 refusé (NRC 35) ; aucun nouvel essai automatique",
    "BCU 27 02 abgelehnt (NRC 35); kein automatischer Neuversuch",
    "BCU 27 02 rechazado (NRC 35); sin reintento automático"
  };
  assert(i18n::translate("no BCU response") == response[TD5_LOG_LANGUAGE]);
  assert(i18n::translate("12.345 no BCU response") == std::string("12.345 ")+response[TD5_LOG_LANGUAGE]);
  assert(i18n::translate("Attempt 2 of 6") == retry[TD5_LOG_LANGUAGE]);
  assert(i18n::translate("BCU 27 02 rejected (NRC 35); no automatic retry") == rejected[TD5_LOG_LANGUAGE]);
  assert(i18n::translate("61 D8 00 01 27 FF") == "61 D8 00 01 27 FF");
  assert(i18n::translate("BCU 27 02: no BCU response; unlock not confirmed").find(response[TD5_LOG_LANGUAGE]) != std::string::npos);
  assert(i18n::translate("-- fast init (high 25.0 ms)").find("25.0 ms") != std::string::npos);
  assert(i18n::translate("opaque_identifier") == "opaque_identifier");
  std::cout << "OK: serial locale " << TD5_LOG_LANGUAGE << '\n';
}
