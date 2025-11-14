#pragma once

#include <memory>
#include <string>

#include "aws_ses_request_builder.h"
#include "http_client.h"

namespace aws_ses {

class AwsSesClient {
public:
    AwsSesClient(AwsCredentials credentials,
                 std::string region,
                 std::unique_ptr<HttpClient> http_client = nullptr,
                 AwsSesRequestBuilder request_builder = AwsSesRequestBuilder{});

    HttpResponse SendEmail(const EmailContent &content) const;

private:
    AwsCredentials credentials_;
    std::string region_;
    std::unique_ptr<HttpClient> http_client_;
    AwsSesRequestBuilder request_builder_;
};

}  // namespace aws_ses
