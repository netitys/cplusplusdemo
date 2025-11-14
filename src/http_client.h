#pragma once

#include <map>
#include <string>

namespace aws_ses {

struct HttpResponse {
    int status_code;
    std::string body;
};

class HttpClient {
public:
    virtual ~HttpClient() = default;
    virtual HttpResponse Post(const std::string &host,
                              const std::string &path,
                              const std::map<std::string, std::string> &headers,
                              const std::string &body,
                              const std::string &content_type) = 0;
};

}  // namespace aws_ses
