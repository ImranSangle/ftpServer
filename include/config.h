#pragma once

#include <string>

#define CONFIG_PATH "/.config/imu-ftp/imu-ftp_config.json"

struct Config {
    std::string ipAddress;
    std::string port;
    std::string passive_port_start;
    std::string passive_port_end;
};

bool load_config(Config& r_config);

void save_config(const Config& l_config);
