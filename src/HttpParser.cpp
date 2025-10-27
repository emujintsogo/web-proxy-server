#include "HttpParser.h"
#include <sstream>
#include <algorithm>
#include <iostream>
#include <map>

using namespace std;

/*
    Parses a raw HTTP request into an HttpRequest object
*/
HttpRequest HttpParser::parse_request(const string &raw_request)
{
    HttpRequest req;
    istringstream stream(raw_request);
    string line;

    // ----- Parse the request line -----
    getline(stream, line);
    if (!line.empty() && line.back() == '\r')
        line.pop_back();

    istringstream req_line(line);
    // Writes whitespace-separated words from req_line into HttpRequest data members
    req_line >> req.method >> req.url >> req.version;

    // ----- Parse headers until reaching an empty line -----
    while (getline(stream, line))
    {
        // Remove trailing \r if present
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            break;

        size_t colon = line.find(':');
        if (colon != string::npos)
        {
            string key = line.substr(0, colon);
            string value = line.substr(colon + 1);
            value.erase(remove_if(value.begin(), value.end(), ::isspace), value.end());
            req.headers[key] = value;
        }
    }

    // ----- Parses body (if any) -----
    string body;
    while (getline(stream, line))
    {
        body += line + "\n";
    }
    req.body = body;

    return req;
}

string HttpRequest::getHost() const
{
    // Try to find the Host header first
    auto it = headers.find("Host");
    return it->second;
}

int HttpRequest::getPort() const
{
    string host = getHost();
    size_t colon = host.find(':');
    if (colon != string::npos)
        return stoi(host.substr(colon + 1));

    return 80; // default HTTP port
}

string HttpRequest::getPath() const
{
    string temp = url;
    size_t slash = temp.find('/', 7); // skips "http://"
    if (slash != string::npos)
        return temp.substr(slash);
    return "/";
}

// for debugging
void HttpRequest::print_request() const
{
    cout << "Method: " << method << endl;
    cout << "URL: " << url << endl;
    cout << "Version: " << version << endl;
    cout << "=== Header Begin ===: " << endl;
    for (const auto &pair : headers)
    {
        std::cout << pair.first << " : " << pair.second << std::endl;
    }
    cout << "=== Header End ===: " << endl;
}