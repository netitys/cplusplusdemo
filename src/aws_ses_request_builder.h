#pragma once

#include <map>
#include <string>

#include "aws_signer.h"

namespace aws_ses {

struct EmailContent {
    std::string from_address;
    std::string to_address;
    std::string subject;
    std::string body_text;
    std::string body_html;
};

struct AwsSesRequest {
    std::string host;
    std::string path;
    std::map<std::string, std::string> headers;
    std::string body;
    std::string content_type;
};

class AwsSesRequestBuilder {
public:
    explicit AwsSesRequestBuilder(std::string timestamp_override = "");

    AwsSesRequest BuildSendEmailRequest(const AwsCredentials &credentials,
                                        const std::string &region,
                                        const EmailContent &content) const;

private:
    std::string timestamp_override_;

    std::string BuildPayload(const EmailContent &content) const;
    static std::string EscapeJson(const std::string &value);
};

}  // namespace aws_ses
