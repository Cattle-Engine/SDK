#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <ce_common/result.hpp>
#include <ce_common/async_result.hpp>

#include "ce_bspc/constants.hpp"
#include "ce_bspc/geometry/brush.hpp"

namespace CE::BSPC::IO {
    struct MapDocument {
        uint32_t version = Constants::kCEMapSourceVersion;
        std::vector<Brush> structural_brushes;
        std::vector<Brush> detail_brushes;
    };

    Result<MapDocument> LoadMapDocument(
        const std::string& path,
        CE::Common::Progress* progress = nullptr
    );
}
