#include "aws_ses_client.h"

#include <utility>

#include "httplib_http_client.h"

namespace aws_ses {

AwsSesClient::AwsSesClient(AwsCredentials credentials,
                           std::string region,
                           std::unique_ptr<HttpClient> http_client,
                           AwsSesRequestBuilder request_builder)
    : credentials_(std::move(credentials)),
      region_(std::move(region)),
      http_client_(http_client ? std::move(http_client) : std::make_unique<HttplibHttpClient>()),
      request_builder_(std::move(request_builder)) {}

HttpResponse AwsSesClient::SendEmail(const EmailContent& content) const {
    AwsSesRequest request = request_builder_.BuildSendEmailRequest(credentials_, region_, content);
    return http_client_->Post(request.host, request.path, request.headers, request.body, request.content_type);
}

}  // namespace aws_ses
