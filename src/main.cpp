#include <cstdlib>
#include <iostream>
#include <string>

#include "aws_ses_client.h"

namespace {

std::string GetEnv(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string(value);
}

}  // namespace

int main() {
    aws_ses::AwsCredentials credentials{
        GetEnv("AWS_ACCESS_KEY_ID"),
        GetEnv("AWS_SECRET_ACCESS_KEY"),
        GetEnv("AWS_SESSION_TOKEN"),
    };

    if (credentials.access_key_id.empty() || credentials.secret_access_key.empty()) {
        std::cerr << "AWS_ACCESS_KEY_ID and AWS_SECRET_ACCESS_KEY must be set in the environment." << std::endl;
        return 1;
    }

    std::string region = GetEnv("AWS_REGION");
    if (region.empty()) {
        region = "us-east-1";
    }

    aws_ses::EmailContent email_content{};
    email_content.from_address = "codex@boostwith.ai";
    email_content.to_address = "heikki@boostwith.ai";
    email_content.subject = "AWS SES HTTP API test";
    email_content.body_text = "Hello from the AWS SES HTTP API demo!";

    try {
        aws_ses::AwsSesClient client(std::move(credentials), region);
        aws_ses::HttpResponse response = client.SendEmail(email_content);
        std::cout << "SES response status: " << response.status_code << std::endl;
        std::cout << "SES response body: " << response.body << std::endl;
        if (response.status_code >= 200 && response.status_code < 300) {
            std::cout << "Email submission succeeded." << std::endl;
            return 0;
        }

        std::cerr << "Email submission returned non-success status." << std::endl;
        return 2;
    } catch (const std::exception& ex) {
        std::cerr << "Failed to send email: " << ex.what() << std::endl;
        return 1;
    }
}
