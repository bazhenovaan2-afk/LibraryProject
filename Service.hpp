#pragma once

#include <algorithm>
#include <cctype>
#include <string>

#include "Errors.hpp"

class Acceptor final {
    public:
        static void inspect(const std::string& title) {
            std::string low = title;
            std::transform(low.begin(), low.end(), low.begin(), ::tolower);

            if (low.find("damaged") != std::string::npos) {
                throw InspectionError("inspection rejected");
            }
        }
};
