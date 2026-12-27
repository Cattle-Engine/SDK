#include "ce_sdk/http_client.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <memory>
#include <utility>

namespace CESDK {
    namespace {
        struct ProgressContext {
            CURL* curl;
            const HttpClient::Progress* report;
        };

        int ProgressCallback(void* userdata, curl_off_t total, curl_off_t now, curl_off_t, curl_off_t) {
            const auto* context = static_cast<ProgressContext*>(userdata);
            long status = 0;
            curl_easy_getinfo(context->curl, CURLINFO_RESPONSE_CODE, &status);

            // Skip redirect and error bodies.
            if (status == 200 && now > 0) {
                try {
                    (*context->report)(now, total);
                } catch (...) {
                    return 1; // Exceptions must not cross into libcurl.
                }
            }

            return 0;
        }

        class CurlGlobal {
        public:
            CurlGlobal() {
                mInitialized = curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
            }

            ~CurlGlobal() {
                if (mInitialized) {
                    curl_global_cleanup();
                }
            }

            bool IsInitialized() const {
                return mInitialized;
            }

        private:
            bool mInitialized = false;
        };

        CurlGlobal& GetCurlGlobal() {
            static CurlGlobal instance;
            return instance;
        }

        struct CurlSlistDeleter {
            void operator()(curl_slist* list) const {
                curl_slist_free_all(list);
            }
        };

        using CurlSlistPtr = std::unique_ptr<curl_slist, CurlSlistDeleter>;

        std::string Trim(const std::string& value) {
            const auto first = value.find_first_not_of(" \t\r\n");

            if (first == std::string::npos) {
                return {};
            }

            const auto last = value.find_last_not_of(" \t\r\n");

            return value.substr(first, last - first + 1);
        }

        std::string ToLower(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
                return static_cast<char>(std::tolower(character));
            });

            return value;
        }
    }

    bool HttpClient::Response::Success() const {
        return status_code >= 200 && status_code < 300;
    }

    HttpClient::HttpClient(long timeout)
        : mTimeout(timeout) {
        if (!GetCurlGlobal().IsInitialized()) {
            mLastError = "Failed to initialize libcurl.";
            return;
        }

        mHandle = curl_easy_init();

        if (mHandle == nullptr) {
            mLastError = "Failed to create CURL handle.";
        }
    }

    HttpClient::~HttpClient() {
        if (mHandle != nullptr) {
            curl_easy_cleanup(static_cast<CURL*>(mHandle));
        }
    }

    HttpClient::HttpClient(HttpClient&& other) noexcept
        : mHandle(std::exchange(other.mHandle, nullptr)),
          mTimeout(other.mTimeout),
          mConnectTimeout(other.mConnectTimeout),
          mFollowRedirects(other.mFollowRedirects),
          mUserAgent(std::move(other.mUserAgent)),
          mLastError(std::move(other.mLastError)),
          mHeaders(std::move(other.mHeaders)) {
    }

    HttpClient& HttpClient::operator=(HttpClient&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        if (mHandle != nullptr) {
            curl_easy_cleanup(static_cast<CURL*>(mHandle));
        }

        mHandle = std::exchange(other.mHandle, nullptr);

        mTimeout = other.mTimeout;
        mConnectTimeout = other.mConnectTimeout;
        mFollowRedirects = other.mFollowRedirects;

        mUserAgent = std::move(other.mUserAgent);
        mLastError = std::move(other.mLastError);
        mHeaders = std::move(other.mHeaders);

        return *this;
    }

    void HttpClient::SetTimeout(long milliseconds) {
        mTimeout = milliseconds;
    }

    void HttpClient::SetConnectTimeout(long milliseconds) {
        mConnectTimeout = milliseconds;
    }

    void HttpClient::SetFollowRedirects(bool enabled) {
        mFollowRedirects = enabled;
    }

    void HttpClient::SetUserAgent(const std::string& user_agent) {
        mUserAgent = user_agent;
    }

    void HttpClient::SetHeader(const std::string& key, const std::string& value) {
        mHeaders[key] = value;
    }

    void HttpClient::RemoveHeader(const std::string& key) {
        mHeaders.erase(key);
    }

    void HttpClient::ClearHeaders() {
        mHeaders.clear();
    }

    std::optional<HttpClient::Response> HttpClient::Get(const std::string& url) {
        return Request("GET", url);
    }

    std::optional<HttpClient::Response> HttpClient::Post(
        const std::string& url,
        const std::string& body
    ) {
        return Request("POST", url, body);
    }

    std::optional<HttpClient::Response> HttpClient::Put(
        const std::string& url,
        const std::string& body
    ) {
        return Request("PUT", url, body);
    }

    std::optional<HttpClient::Response> HttpClient::Delete(const std::string& url) {
        return Request("DELETE", url);
    }

    std::optional<HttpClient::Response> HttpClient::Download(
        const std::string& url,
        const std::filesystem::path& destination,
        const Progress& progress
    ) {
        std::ofstream file(destination, std::ios::binary | std::ios::trunc);

        if (!file) {
            mLastError = "Failed to open download file.";
            return std::nullopt;
        }

        auto response = Request("GET", url, "", &file, progress ? &progress : nullptr);
        file.close();

        if (response && !file) {
            mLastError = "Failed to write download file.";
            return std::nullopt;
        }

        return response;
    }

    size_t HttpClient::FileCallback(
        char* data,
        size_t size,
        size_t count,
        void* userdata
    ) {
        const size_t bytes = size * count;
        auto* file = static_cast<std::ofstream*>(userdata);

        file->write(data, static_cast<std::streamsize>(bytes));

        return *file ? bytes : 0;
    }

    const std::string& HttpClient::LastError() const {
        return mLastError;
    }

    size_t HttpClient::WriteCallback(
        char* data,
        size_t size,
        size_t count,
        void* userdata
    ) {
        const size_t bytes = size * count;
        auto* response = static_cast<Response*>(userdata);

        response->body.append(data, bytes);

        return bytes;
    }

    size_t HttpClient::HeaderCallback(
        char* data,
        size_t size,
        size_t count,
        void* userdata
    ) {
        const size_t bytes = size * count;
        auto* response = static_cast<Response*>(userdata);

        const std::string line(data, bytes);
        const size_t separator = line.find(':');

        if (separator == std::string::npos) {
            return bytes;
        }

        const std::string key = ToLower(Trim(line.substr(0, separator)));
        const std::string value = Trim(line.substr(separator + 1));

        response->headers[key] = value;

        return bytes;
    }

    std::optional<HttpClient::Response> HttpClient::Request(
        const std::string& method,
        const std::string& url,
        const std::string& body,
        std::ofstream* sink,
        const Progress* progress
    ) {
        mLastError.clear();

        if (mHandle == nullptr) {
            mLastError = "CURL handle is not initialized.";
            return std::nullopt;
        }

        auto* curl = static_cast<CURL*>(mHandle);

        Response response;
        CURLcode result = CURLE_OK;

        char error_buffer[CURL_ERROR_SIZE] = {};

        CurlSlistPtr request_headers(nullptr);

        for (const auto& [key, value] : mHeaders) {
            const std::string header = key + ": " + value;

            curl_slist* updated = curl_slist_append(request_headers.get(), header.c_str());

            if (updated == nullptr) {
                mLastError = "Failed to allocate request headers.";
                return std::nullopt;
            }

            request_headers.release();
            request_headers.reset(updated);
        }

        curl_easy_reset(curl);

        curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, error_buffer);
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, mTimeout);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, mConnectTimeout);

        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, mFollowRedirects ? 1L : 0L);
        curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 10L);

        curl_easy_setopt(curl, CURLOPT_USERAGENT, mUserAgent.c_str());

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, HeaderCallback);
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, &response);

        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

        if (request_headers) {
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, request_headers.get());
        }

        if (method == "POST") {
            curl_easy_setopt(curl, CURLOPT_POST, 1L);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(body.size()));
        } else if (method == "GET") {
            curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
        } else {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());

            if (!body.empty()) {
                curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
                curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(body.size()));
            }
        }

        if (sink != nullptr) {
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, FileCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, sink);

            curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 0L);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);

            curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https");
            curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "https");
        }

        ProgressContext context{curl, progress};

        if (progress != nullptr) {
            curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
            curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
            curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &context);
        }

        result = curl_easy_perform(curl);

        if (result != CURLE_OK) {
            mLastError = error_buffer[0] != '\0'
                ? error_buffer
                : curl_easy_strerror(result);

            return std::nullopt;
        }

        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.status_code);

        char* effective_url = nullptr;

        if (curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &effective_url) == CURLE_OK
            && effective_url != nullptr) {
            response.effective_url = effective_url;
        }

        return response;
    }
}
