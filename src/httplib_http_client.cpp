#include "httplib_http_client.h"

#include <httplib.h>

#include <sstream>
#include <stdexcept>

namespace aws_ses {

HttpResponse HttplibHttpClient::Post(const std::string& host,
                                     const std::string& path,
                                     const std::map<std::string, std::string>& headers,
                                     const std::string& body,
                                     const std::string& content_type) {
    httplib::SSLClient client(host.c_str(), 443);
    client.enable_server_certificate_verification(true);

    httplib::Headers request_headers;
    for (const auto& header : headers) {
        request_headers.emplace(header.first, header.second);
    }

    auto result = client.Post(path.c_str(), request_headers, body, content_type.c_str());
    if (!result) {
        std::ostringstream oss;
        oss << "Failed to execute HTTPS POST: " << httplib::to_string(result.error());
        throw std::runtime_error(oss.str());
    }

    return {result->status, result->body};
}

}  // namespace aws_ses
