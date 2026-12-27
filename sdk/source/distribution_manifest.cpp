#include <format>

#include <yaml-cpp/exceptions.h>
#include <yaml-cpp/yaml.h>

#include "ce_sdk/http_client.hpp"
#include "ce_sdk/distribution_manifest.hpp"

namespace CESDK {
    Result<DistributionManifest> FetchDistributionManifest(const std::string& url) {
        HttpClient http;

        auto response = http.Get(url);

        if (!response.has_value()) {
            return {std::nullopt, http.LastError()};
        }

        if (!response->Success()) {
            return {std::nullopt, std::format("HTTP Error: {}", response->status_code)};
        }

        if (response->body.empty()) {
            return {std::nullopt, "Requested body was empty!"};
        }

        try {
            const YAML::Node root = YAML::Load(response->body);

            if (!root.IsMap()) {
                return {std::nullopt, "Invalid distribution manifest: Root must be a mapping."};
            }

            auto manifest = root.as<DistributionManifest>();

            return {std::move(manifest), ""};
        } catch (const YAML::Exception& e) {
            return {std::nullopt, e.what()};
        }
    }
}