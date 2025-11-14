#pragma once

#include <memory>

#include "http_client.h"

namespace aws_ses {

class HttplibHttpClient : public HttpClient {
public:
    HttpResponse Post(const std::string &host,
                      const std::string &path,
                      const std::map<std::string, std::string> &headers,
                      const std::string &body,
                      const std::string &content_type) override;
};

}  // namespace aws_ses
