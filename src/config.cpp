#include <fstream>

#include "config.h"
#include "json.hpp"
#include "log.h"

using namespace nlohmann;

extern std::string path_home;

bool load_config(Config& r_config) {

    std::ifstream input(path_home + CONFIG_PATH, std::ios::binary);

    if (input.is_open()) {
        json j_config = json::parse(input);

        try {

            r_config.ipAddress = j_config["ipAddress"];
            r_config.port = j_config["port"];
            r_config.passive_port_start = j_config["passivePortStart"];
            r_config.passive_port_end = j_config["passivePortEnd"];

        } catch (json::exception e) {
            LOG(e.what());
        }

        input.close();

        return true;
    }

    return false;
}

bool save_config(const Config& l_config) {

    std::ofstream output(path_home + CONFIG_PATH, std::ios::binary);

    if (output.is_open()) {

        json j_config;
        j_config["ipAddress"] = l_config.ipAddress;
        j_config["port"] = l_config.port;
        j_config["passivePortStart"] = l_config.passive_port_start;
        j_config["passivePortEnd"] = l_config.passive_port_end;

        output << j_config.dump(4);
        output.close();
        return true;
    }

    return false;
}
