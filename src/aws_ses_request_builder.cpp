#include "aws_ses_request_builder.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace aws_ses {
namespace {

constexpr char kContentType[] = "application/json";
constexpr char kEndpointPrefix[] = "email.";
constexpr char kEndpointSuffix[] = ".amazonaws.com";
constexpr char kSendEmailPath[] = "/v2/email/outbound-emails";

std::string JoinSignedHeaders(const std::map<std::string, std::string>& headers) {
    std::ostringstream oss;
    bool first = true;
    for (const auto& header : headers) {
        if (!first) {
            oss << ';';
        }
        oss << header.first;
        first = false;
    }
    return oss.str();
}

}  // namespace

AwsSesRequestBuilder::AwsSesRequestBuilder(std::string timestamp_override)
    : timestamp_override_(std::move(timestamp_override)) {}

AwsSesRequest AwsSesRequestBuilder::BuildSendEmailRequest(const AwsCredentials& credentials,
                                                          const std::string& region,
                                                          const EmailContent& content) const {
    if (credentials.access_key_id.empty() || credentials.secret_access_key.empty()) {
        throw std::invalid_argument("AWS credentials are required");
    }
    if (content.from_address.empty() || content.to_address.empty()) {
        throw std::invalid_argument("Both from and to addresses must be provided");
    }

    const std::string payload = BuildPayload(content);
    const std::string payload_hash = Sha256Hex(payload);

    const std::string timestamp = timestamp_override_.empty() ? GenerateTimestamp() : timestamp_override_;
    if (timestamp.size() < 16) {
        throw std::invalid_argument("Timestamp must be in ISO8601 basic format");
    }
    const std::string date = timestamp.substr(0, 8);

    AwsSesRequest request;
    request.host = kEndpointPrefix + region + kEndpointSuffix;
    request.path = kSendEmailPath;
    request.body = payload;
    request.content_type = kContentType;

    std::map<std::string, std::string> headers;
    headers["content-type"] = kContentType;
    headers["host"] = request.host;
    headers["x-amz-content-sha256"] = payload_hash;
    headers["x-amz-date"] = timestamp;

    const std::string session_token = TrimmedSessionToken(credentials);
    if (!session_token.empty()) {
        headers["x-amz-security-token"] = session_token;
    }

    const std::string canonical_request =
        BuildCanonicalRequest("POST", request.path, "", headers, payload_hash);
    const std::string canonical_request_hash = Sha256Hex(canonical_request);
    const std::string string_to_sign =
        BuildStringToSign(timestamp, date, region, canonical_request_hash);
    const std::string signature = DeriveSignature(credentials, date, region, string_to_sign);
    const std::string signed_headers = JoinSignedHeaders(headers);

    request.headers = headers;
    request.headers["authorization"] =
        BuildAuthorizationHeader(credentials, date, region, signed_headers, signature);
    if (!session_token.empty()) {
        request.headers["x-amz-security-token"] = session_token;
    }

    return request;
}

std::string AwsSesRequestBuilder::BuildPayload(const EmailContent& content) const {
    std::ostringstream body;
    body << '{'
         << "\"FromEmailAddress\":\"" << EscapeJson(content.from_address) << "\",";
    body << "\"Destination\":{\"ToAddresses\":[\"" << EscapeJson(content.to_address) << "\"]},";
    body << "\"Content\":{\"Simple\":{\"Subject\":{\"Data\":\"" << EscapeJson(content.subject)
         << "\"},\"Body\":{\"Text\":{\"Data\":\"" << EscapeJson(content.body_text) << "\"}";
    if (!content.body_html.empty()) {
        body << ",\"Html\":{\"Data\":\"" << EscapeJson(content.body_html) << "\"}";
    }
    body << "}}}}";
    return body.str();
}

std::string AwsSesRequestBuilder::EscapeJson(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (char ch : value) {
        switch (ch) {
            case '\\':
                escaped += "\\\\";
                break;
            case '"':
                escaped += "\\\"";
                break;
            case '\b':
                escaped += "\\b";
                break;
            case '\f':
                escaped += "\\f";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20) {
                    std::ostringstream oss;
                    oss << "\\u" << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
                        << static_cast<int>(static_cast<unsigned char>(ch));
                    escaped += oss.str();
                } else {
                    escaped += ch;
                }
                break;
        }
    }
    return escaped;
}

}  // namespace aws_ses
