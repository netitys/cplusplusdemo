#include "aws_signer.h"

#include <gtest/gtest.h>

namespace aws_ses {
namespace {

TEST(AwsSignerTest, ComputesSha256Hex) {
    const std::string payload = "{\"Foo\":\"Bar\"}";
    EXPECT_EQ(Sha256Hex(payload),
              "424add9fc04ecc6d39b2c12ee958299e93fa55bd29f0b10cb65b2baefaeea402");
}

TEST(AwsSignerTest, BuildsCanonicalRequest) {
    const std::string payload_hash =
        "424add9fc04ecc6d39b2c12ee958299e93fa55bd29f0b10cb65b2baefaeea402";

    std::map<std::string, std::string> headers{
        {"content-type", "application/json"},
        {"host", "email.us-east-1.amazonaws.com"},
        {"x-amz-content-sha256", payload_hash},
        {"x-amz-date", "20150830T123600Z"},
    };

    const std::string canonical_request = BuildCanonicalRequest(
        "POST", "/v2/email/outbound-emails", "", headers, payload_hash);

    const std::string expected =
        "POST\n/v2/email/outbound-emails\n\n"
        "content-type:application/json\n"
        "host:email.us-east-1.amazonaws.com\n"
        "x-amz-content-sha256:424add9fc04ecc6d39b2c12ee958299e93fa55bd29f0b10cb65b2baefaeea402\n"
        "x-amz-date:20150830T123600Z\n\n"
        "content-type;host;x-amz-content-sha256;x-amz-date\n"
        "424add9fc04ecc6d39b2c12ee958299e93fa55bd29f0b10cb65b2baefaeea402";

    EXPECT_EQ(canonical_request, expected);
}

TEST(AwsSignerTest, GeneratesAuthorizationHeader) {
    const std::string payload_hash =
        "424add9fc04ecc6d39b2c12ee958299e93fa55bd29f0b10cb65b2baefaeea402";
    const std::string canonical_request_hash =
        "9627c03c661fe1e62497a77abbe2bcebf23f2a15fa3028d2470993c59dc54686";
    const std::string string_to_sign =
        "AWS4-HMAC-SHA256\n20150830T123600Z\n20150830/us-east-1/ses/aws4_request\n"
        "9627c03c661fe1e62497a77abbe2bcebf23f2a15fa3028d2470993c59dc54686";

    AwsCredentials credentials{"AKIDEXAMPLE",
                               "wJalrXUtnFEMI/K7MDENG+bPxRfiCYEXAMPLEKEY",
                               "   SESSION_TOKEN   "};

    const std::string signature =
        DeriveSignature(credentials, "20150830", "us-east-1", string_to_sign);
    EXPECT_EQ(signature, "e8759a66ed61208a9b391af2f537799933073463a54ece13e01f8313e352752e");

    const std::string authorization = BuildAuthorizationHeader(credentials,
                                                                "20150830",
                                                                "us-east-1",
                                                                "content-type;host;x-amz-content-sha256;x-amz-date",
                                                                signature);

    EXPECT_EQ(authorization,
              "AWS4-HMAC-SHA256 Credential=AKIDEXAMPLE/20150830/us-east-1/ses/aws4_request, "
              "SignedHeaders=content-type;host;x-amz-content-sha256;x-amz-date, Signature="
              "e8759a66ed61208a9b391af2f537799933073463a54ece13e01f8313e352752e");

    EXPECT_EQ(TrimmedSessionToken(credentials), "SESSION_TOKEN");
}

}  // namespace
}  // namespace aws_ses
