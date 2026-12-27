#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "ce_sdk/constants.hpp"

namespace CESDK {
    class HttpClient {
    public:
        struct Response {
            long status_code = 0;
            std::string body;
            std::string effective_url;
            std::map<std::string, std::string> headers;

            bool Success() const;
        };

        // total is 0 when the server does not send a size.
        using Progress = std::function<void(std::int64_t received, std::int64_t total)>;

        explicit HttpClient(long timeout = 10000);
        ~HttpClient();

        HttpClient(const HttpClient&) = delete;
        HttpClient& operator=(const HttpClient&) = delete;

        HttpClient(HttpClient&& other) noexcept;
        HttpClient& operator=(HttpClient&& other) noexcept;

        void SetTimeout(long milliseconds);
        void SetConnectTimeout(long milliseconds);
        void SetFollowRedirects(bool enabled);
        void SetUserAgent(const std::string& user_agent);

        void SetHeader(const std::string& key, const std::string& value);
        void RemoveHeader(const std::string& key);
        void ClearHeaders();

        std::optional<Response> Get(const std::string& url);
        std::optional<Response> Post(const std::string& url, const std::string& body);
        std::optional<Response> Put(const std::string& url, const std::string& body);
        std::optional<Response> Delete(const std::string& url);

        // Streams the response to a file. HTTPS only; aborts on a stalled
        // transfer instead of applying the total timeout.
        std::optional<Response> Download(
            const std::string& url,
            const std::filesystem::path& destination,
            const Progress& progress = {}
        );

        const std::string& LastError() const;

    private:
        void* mHandle = nullptr;

        long mTimeout = 10000;
        long mConnectTimeout = 5000;

        bool mFollowRedirects = true;

        std::string mUserAgent = std::string("CESDK/") + Constants::kVersionString;
        std::string mLastError;

        std::map<std::string, std::string> mHeaders;

        std::optional<Response> Request(
            const std::string& method,
            const std::string& url,
            const std::string& body = "",
            std::ofstream* sink = nullptr,
            const Progress* progress = nullptr
        );

        static size_t FileCallback(
            char* data,
            size_t size,
            size_t count,
            void* userdata
        );

        static size_t WriteCallback(
            char* data,
            size_t size,
            size_t count,
            void* userdata
        );

        static size_t HeaderCallback(
            char* data,
            size_t size,
            size_t count,
            void* userdata
        );
    };
}
