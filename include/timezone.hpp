#include <Arduino.h>
#include <Preferences.h>

String ianaToPosix(const String& iana);
String fetchTimezone();

void setupTimezone(Preferences& prefs);