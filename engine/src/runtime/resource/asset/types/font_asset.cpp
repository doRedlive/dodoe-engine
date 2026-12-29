// do@Redlive

#include "font_asset.h"

#include <fstream>

namespace dodoe {

    Bool FontAsset::loadFromSource(const String& absolute_source_path) {
        std::ifstream file(absolute_source_path.c_str(), std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return false;
        }
        const std::streamoff length = file.tellg();
        if (length < 16 || length > 64 * 1024 * 1024) {
            return false;
        }
        m_bytes.resize(static_cast<Size_t>(length));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(m_bytes.data()), length)) {
            m_bytes.clear();
            return false;
        }
        return true;
    }

}
