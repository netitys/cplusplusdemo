#pragma once

#include <map>
#include <string>

namespace aws_ses {

struct AwsCredentials {
    std::string access_key_id;
    std::string secret_access_key;
    std::string session_token;
};

std::string TrimmedSessionToken(const AwsCredentials &credentials);

std::string Sha256Hex(const std::string &data);

std::string BuildCanonicalRequest(
    const std::string &method,
    const std::string &path,
    const std::string &query_string,
    const std::map<std::string, std::string> &headers,
    const std::string &payload_hash);

std::string BuildStringToSign(
    const std::string &timestamp,
    const std::string &date,
    const std::string &region,
    const std::string &canonical_request_hash);

std::string DeriveSignature(
    const AwsCredentials &credentials,
    const std::string &date,
    const std::string &region,
    const std::string &string_to_sign);

std::string BuildAuthorizationHeader(
    const AwsCredentials &credentials,
    const std::string &date,
    const std::string &region,
    const std::string &signed_headers,
    const std::string &signature);

std::string GenerateTimestamp();

}  // namespace aws_ses
