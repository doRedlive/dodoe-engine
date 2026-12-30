// do@Redlive

#include "cake_script_asset.h"

#include <fstream>
#include <sstream>

namespace dodoe {

    Bool CakeScriptAsset::loadFromSource(const String& absolute_source_path) {
        std::ifstream file(absolute_source_path.c_str(), std::ios::binary);
        if (!file.is_open()) {
            return false;
        }
        std::ostringstream buffer;
        buffer << file.rdbuf();
        if (file.bad()) {
            return false;
        }
        m_source = buffer.str();
        return true;
    }

}
