#include "aws_signer.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace aws_ses {
namespace {

std::string ToHex(const unsigned char* data, std::size_t length) {
    std::ostringstream oss;
    for (std::size_t i = 0; i < length; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0')
            << static_cast<int>(data[i]);
    }
    return oss.str();
}

std::vector<unsigned char> HmacSha256(const std::string& key, const std::string& data) {
    unsigned int len = SHA256_DIGEST_LENGTH;
    std::vector<unsigned char> result(len);

    unsigned char* output = HMAC(EVP_sha256(),
                                 reinterpret_cast<const unsigned char*>(key.data()),
                                 static_cast<int>(key.size()),
                                 reinterpret_cast<const unsigned char*>(data.data()),
                                 data.size(),
                                 result.data(),
                                 &len);
    if (output == nullptr) {
        throw std::runtime_error("Failed to compute HMAC-SHA256");
    }

    result.resize(len);
    return result;
}

}  // namespace

std::string TrimmedSessionToken(const AwsCredentials& credentials) {
    if (credentials.session_token.empty()) {
        return "";
    }
    std::string token = credentials.session_token;
    token.erase(token.begin(),
                std::find_if(token.begin(), token.end(), [](unsigned char ch) { return !std::isspace(ch); }));
    token.erase(
        std::find_if(token.rbegin(), token.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
        token.end());
    return token;
}

std::string Sha256Hex(const std::string& data) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(data.data()), data.size(), hash);
    return ToHex(hash, SHA256_DIGEST_LENGTH);
}

std::string BuildCanonicalRequest(const std::string& method,
                                  const std::string& path,
                                  const std::string& query_string,
                                  const std::map<std::string, std::string>& headers,
                                  const std::string& payload_hash) {
    std::ostringstream canonical_headers_stream;
    std::ostringstream signed_headers_stream;
    bool first = true;
    for (const auto& header : headers) {
        canonical_headers_stream << header.first << ':' << header.second << '\n';
        if (!first) {
            signed_headers_stream << ';';
        }
        signed_headers_stream << header.first;
        first = false;
    }

    std::ostringstream canonical_request;
    canonical_request << method << '\n'
                      << path << '\n'
                      << query_string << '\n'
                      << canonical_headers_stream.str() << '\n'
                      << signed_headers_stream.str() << '\n'
                      << payload_hash;
    return canonical_request.str();
}

std::string BuildStringToSign(const std::string& timestamp,
                              const std::string& date,
                              const std::string& region,
                              const std::string& canonical_request_hash) {
    std::ostringstream oss;
    oss << "AWS4-HMAC-SHA256\n"
        << timestamp << '\n'
        << date << '/' << region << "/ses/aws4_request\n"
        << canonical_request_hash;
    return oss.str();
}

std::string DeriveSignature(const AwsCredentials& credentials,
                            const std::string& date,
                            const std::string& region,
                            const std::string& string_to_sign) {
    const std::string k_date_key = "AWS4" + credentials.secret_access_key;
    auto k_date = HmacSha256(k_date_key, date);
    auto k_region = HmacSha256(std::string(reinterpret_cast<const char*>(k_date.data()), k_date.size()), region);
    auto k_service =
        HmacSha256(std::string(reinterpret_cast<const char*>(k_region.data()), k_region.size()), "ses");
    auto k_signing = HmacSha256(std::string(reinterpret_cast<const char*>(k_service.data()), k_service.size()),
                                "aws4_request");
    auto signature_bytes = HmacSha256(
        std::string(reinterpret_cast<const char*>(k_signing.data()), k_signing.size()), string_to_sign);
    return ToHex(signature_bytes.data(), signature_bytes.size());
}

std::string BuildAuthorizationHeader(const AwsCredentials& credentials,
                                     const std::string& date,
                                     const std::string& region,
                                     const std::string& signed_headers,
                                     const std::string& signature) {
    std::ostringstream oss;
    oss << "AWS4-HMAC-SHA256 Credential="
        << credentials.access_key_id << '/' << date << '/' << region << "/ses/aws4_request, SignedHeaders="
        << signed_headers << ", Signature=" << signature;
    return oss.str();
}

std::string GenerateTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto tm = *gmtime(&time);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%dT%H%M%SZ");
    return oss.str();
}

}  // namespace aws_ses
