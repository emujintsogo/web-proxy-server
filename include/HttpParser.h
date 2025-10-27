#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <map>

struct HttpRequest
{
public:
    std::string method;
    std::string url;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;

    std::string getHost() const;
    int getPort() const;
    std::string getPath() const;
    void print_request() const;
};

class HttpParser
{
public:
    static HttpRequest parse_request(const std::string &raw_request);
};

#endif