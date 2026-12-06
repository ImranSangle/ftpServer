#include <fstream>

#include "config.h"
#include "json.hpp"
#include "log.h"

using namespace nlohmann;

extern std::string path_home;

void load_config(Config& r_config) {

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
    }
}

void save_config(const Config& l_config) {
}
