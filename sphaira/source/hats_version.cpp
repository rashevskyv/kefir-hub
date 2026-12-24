#include "hats_version.hpp"
#include "fs.hpp"
#include "log.hpp"
#ifdef __SWITCH2__
#include "kaihen_update.hpp"
#endif

#include <cstring>
#include <string>

namespace sphaira::hats {

std::string getSystemFirmware() {
    SetSysFirmwareVersion ver;
    if (R_SUCCEEDED(setsysInitialize())) {
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&ver))) {
            setsysExit();
            return ver.display_version;
        }
        setsysExit();
    }
    return "Unknown";
}

#ifdef __SWITCH2__ // kaiHEN: no exosphère to ask, no Kefir package on the card
std::string getAtmosphereVersion() { return "Unknown"; }
std::string getKefirVersion() { return ""; }
#else
std::string getAtmosphereVersion() {
    u64 version;
    std::string res = "Unknown";

    // Initialize spl service
    if (R_FAILED(splInitialize())) {
        return res;
    }

    if (R_SUCCEEDED(splGetConfig((SplConfigItem)65000, &version))) {
        res = std::to_string((version >> 56) & ((1 << 8) - 1)) + "." +
              std::to_string((version >> 48) & ((1 << 8) - 1)) + "." +
              std::to_string((version >> 40) & ((1 << 8) - 1));
    }

    splExit();
    return res;
}

std::string getKefirVersion() {
    FILE* f = fopen("/switch/kefir-updater/version", "r");
    if (f) {
        char buf[64];
        if (fgets(buf, sizeof(buf), f)) {
            fclose(f);
            size_t len = std::strlen(buf);
            while (len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n' || buf[len - 1] == ' ')) {
                buf[--len] = '\0';
            }
            char* start = buf;
            while (*start == ' ' || *start == '\t') {
                start++;
            }
            if (*start != '\0' && std::strcmp(start, "Not Found") != 0 && std::strcmp(start, "Unknown") != 0) {
                std::string s(start);
                if (s.rfind("kefir", 0) != 0 && s.rfind("Kefir", 0) != 0) {
                    return "Kefir " + s;
                }
                return s;
            }
        } else {
            fclose(f);
        }
    }

    return "";
}
#endif

std::string getSystemVersionString() {
    std::string fw = getSystemFirmware();
#ifdef __SWITCH2__
    // no Atmosphere here: show the kaiHEN build on the card (a build date).
    const auto kaihen = kaihen_update::InstalledVersion();
    const std::string cfw = kaihen == "?" ? "kaiHEN" : "kaiHEN " + kaihen;
#else
    const auto ams = getAtmosphereVersion();
    const std::string cfw = ams == "Unknown" ? "" : "AMS " + ams;
#endif
    std::string kefir = getKefirVersion();

    std::string sys_str;
    if (fw != "Unknown" && !cfw.empty()) {
        sys_str = fw + "|" + cfw;
    } else if (fw != "Unknown") {
        sys_str = fw;
    } else {
        sys_str = cfw;
    }

    if (!kefir.empty()) {
        if (!sys_str.empty()) {
            return kefir + " · " + sys_str;
        }
        return kefir;
    }
    return sys_str;
}

bool isErista() {
    u64 hardware_type;
    bool result = true; // Default to Erista if unknown

    if (R_FAILED(splInitialize())) {
        return result;
    }

    if (R_SUCCEEDED(splGetConfig(SplConfigItem_HardwareType, &hardware_type))) {
        // Erista types are 0 (Icosa), 1 (Copper)
        // Mariko types are 2 (Hoag), 3 (Iowa), 4 (Calcio), 5 (Aula)
        result = hardware_type <= 1;
    }

    splExit();
    return result;
}

} // namespace sphaira::hats
