#include "aws_ses_client.h"

#include <gtest/gtest.h>

#include <memory>

namespace aws_ses {
namespace {

class CapturingHttpClient : public HttpClient {
public:
    HttpResponse Post(const std::string &host,
                      const std::string &path,
                      const std::map<std::string, std::string> &headers,
                      const std::string &body,
                      const std::string &content_type) override {
        last_host = host;
        last_path = path;
        last_headers = headers;
        last_body = body;
        last_content_type = content_type;
        return {202, "accepted"};
    }

    std::string last_host;
    std::string last_path;
    std::map<std::string, std::string> last_headers;
    std::string last_body;
    std::string last_content_type;
};

TEST(AwsSesClientIntegrationTest, BuildsSignedRequestAndInvokesHttpClient) {
    AwsCredentials credentials{"AKIDEXAMPLE",
                               "wJalrXUtnFEMI/K7MDENG+bPxRfiCYEXAMPLEKEY",
                               "security-token"};

    auto stub_client = std::make_unique<CapturingHttpClient>();
    auto *captured = stub_client.get();

    AwsSesRequestBuilder builder{"20150830T123600Z"};
    AwsSesClient client(credentials, "us-east-1", std::move(stub_client), builder);

    EmailContent content;
    content.from_address = "codex@boostwith.ai";
    content.to_address = "heikki@boostwith.ai";
    content.subject = "Integration Test";
    content.body_text = "Testing AWS SES request construction.";

    HttpResponse response = client.SendEmail(content);

    EXPECT_EQ(response.status_code, 202);
    EXPECT_EQ(response.body, "accepted");

    ASSERT_NE(captured, nullptr);
    EXPECT_EQ(captured->last_host, "email.us-east-1.amazonaws.com");
    EXPECT_EQ(captured->last_path, "/v2/email/outbound-emails");
    EXPECT_EQ(captured->last_content_type, "application/json");
    EXPECT_FALSE(captured->last_body.empty());

    auto authorization = captured->last_headers.find("authorization");
    ASSERT_NE(authorization, captured->last_headers.end());
    EXPECT_NE(authorization->second.find("Credential=AKIDEXAMPLE/20150830/us-east-1/ses/aws4_request"),
              std::string::npos);

    auto date_header = captured->last_headers.find("x-amz-date");
    ASSERT_NE(date_header, captured->last_headers.end());
    EXPECT_EQ(date_header->second, "20150830T123600Z");

    auto token_header = captured->last_headers.find("x-amz-security-token");
    ASSERT_NE(token_header, captured->last_headers.end());
    EXPECT_EQ(token_header->second, "security-token");
}

}  // namespace
}  // namespace aws_ses
