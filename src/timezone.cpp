#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>

#include "constants.hpp"

String ianaToPosix(const String& iana) {
    if (iana == "America/New_York" || iana == "America/Detroit")
        return "EST5EDT,M3.2.0,M11.1.0";
    if (iana == "America/Chicago")
        return "CST6CDT,M3.2.0,M11.1.0";
    if (iana == "America/Denver" || iana == "America/Boise")
        return "MST7MDT,M3.2.0,M11.1.0";
    if (iana == "America/Phoenix")
        return "MST7"; // No DST
    if (iana == "America/Los_Angeles")
        return "PST8PDT,M3.2.0,M11.1.0";
    if (iana == "America/Anchorage")
        return "AKST9AKDT,M3.2.0,M11.1.0";
    if (iana == "Pacific/Honolulu")
        return "HST10";
    if (iana == "Europe/London")
        return "GMT0BST,M3.5.0/1,M10.5.0";
    if (iana == "Europe/Berlin" || iana == "Europe/Paris")
        return "CET-1CEST,M3.5.0,M10.5.0/3";
    if (iana == "Asia/Tokyo")
        return "JST-9";
    if (iana == "Australia/Sydney")
        return "AEST-10AEDT,M10.1.0,M4.1.0/3";
    return "";
}

String fetchTimezone() {
    HTTPClient http;
    http.begin("https://ipwho.is");

    if (http.GET() == 200) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, http.getString());
        if (error) {
            Serial.print("deserializeJson() returned ");
            Serial.println(error.c_str());
            return "";
        }

        if (doc["success"]) {
            String tz = doc["timezone"]["id"];
            http.end();
            if (tz.length() > 0)
                return tz;
        }
    }
    http.end();
    return "";
}

void setupTimezone(Preferences& prefs) {
    prefs.begin("sys_config", false);
    String cachedTz = prefs.getString("tz", ianaToPosix("UTC0"));

    configTzTime(cachedTz.c_str(), NTP_SERVER);
    Serial.println("Applied Timezone: " + cachedTz);

    String ianaCode = fetchTimezone();
    Serial.println("Fetched IANA code " + ianaCode);
    if (ianaCode.length() > 0) {
        String posixCode = ianaToPosix(ianaCode);

        if (posixCode.length() > 0 and posixCode != cachedTz) {
            prefs.putString("tz", posixCode);
            configTzTime(posixCode.c_str(), NTP_SERVER);
            Serial.println("Updated and cached new timezone: old " + cachedTz + " -> new " +
                           ianaCode);
        } else {
            Serial.println("Timezone unchanged: " + ianaCode);
        }
    } else {
        Serial.println("TZ API lookup failed, staying on cached timezone " + cachedTz);
    }

    prefs.end();
}