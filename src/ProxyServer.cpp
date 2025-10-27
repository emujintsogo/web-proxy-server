#include "ProxyServer.h"
#include "HttpParser.h"

#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <ctime>
#include <sstream>
#include <chrono>

using namespace std;

struct CacheEntry
{
    string response;
    chrono::system_clock::time_point cached_time;
    int max_age; // in seconds
};

// Global cache
map<string, CacheEntry> cache;

// Create ProxyServer object
ProxyServer::ProxyServer(int port_num)
{
    port = port_num;
}

// Helper function to extract max-age from Cache-Control header
int extract_max_age(const string &response)
{
    size_t cache_control_pos = response.find("Cache-Control:");
    if (cache_control_pos == string::npos)
    {
        cache_control_pos = response.find("cache-control:");
    }

    if (cache_control_pos == string::npos)
    {
        return -1;
    }

    size_t line_end = response.find("\r\n", cache_control_pos);
    string cache_control_line = response.substr(cache_control_pos, line_end - cache_control_pos);

    size_t max_age_pos = cache_control_line.find("max-age=");
    if (max_age_pos == string::npos)
    {
        return -1;
    }

    max_age_pos += 8; // Length of "max-age="
    string max_age_str = cache_control_line.substr(max_age_pos);

    stringstream ss(max_age_str);
    int max_age;
    ss >> max_age;

    return max_age;
}

// Checks if response if 200 OK
bool is_200_ok(const string &response)
{
    return response.find("HTTP/1.1 200 OK") == 0 ||
           response.find("HTTP/1.0 200 OK") == 0;
}

// Creates a cache_key by appending path to host
string get_cache_key(const string &host, const string &path)
{
    return host + path;
}

// Runs proxy server
void ProxyServer::run() const
{
    // Creates socket for proxy
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0)
    {
        perror("socket failed");
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(port);

    // Binds the socket to an address and port
    bind(server_socket, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

    // Listens for incoming connections
    if (listen(server_socket, 5) < 0)
    {
        perror("listen failed");
        close(server_socket);
        return;
    }

    cout << "Proxy listening on port " << port << endl;

    // Handles multiple connections using select()
    fd_set read_fds;
    int max_fd = server_socket;

    while (true)
    {
        FD_ZERO(&read_fds);
        FD_SET(server_socket, &read_fds);

        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int activity = select(max_fd + 1, &read_fds, nullptr, nullptr, &timeout);

        if (activity < 0)
        {
            perror("select error");
            continue;
        }

        // Check if there's a new connection on the server socket
        if (FD_ISSET(server_socket, &read_fds))
        {
            int client_socket = accept(server_socket, nullptr, nullptr);
            if (client_socket < 0)
            {
                perror("accept failed");
                continue;
            }
            cout << "\n --- New client connected ---" << endl;

            // reads HTTP request from browser
            char buffer[8192] = {0};
            int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);

            if (bytes_read <= 0)
            {
                cerr << "No data received or error." << endl;
                close(client_socket);
                continue;
            }

            cout << "Received HTTP request:\n"
                 << buffer << endl;

            // Parses request and builds up HttpRequest struct
            HttpRequest req = HttpParser::parse_request(buffer);

            string host = req.getHost();
            int request_port = req.getPort();
            string original_path = req.getPath();

            // Identifies server by my UNI
            string path = original_path;
            if (path.find('?') != string::npos)
                path += "&uni=ket2146";
            else
                path += "?uni=ket2146";

            // Generate cache key (url)
            string cache_key = get_cache_key(host, original_path);

            auto cache_it = cache.find(cache_key);
            if (cache_it != cache.end())
            {
                auto now = chrono::system_clock::now();
                auto age = chrono::duration_cast<chrono::seconds>(
                               now - cache_it->second.cached_time)
                               .count();

                if (age <= cache_it->second.max_age)
                {
                    cout << "Cache found " << cache_key << " (age: " << age << "s)" << endl;
                    send(client_socket, cache_it->second.response.c_str(),
                         cache_it->second.response.size(), 0);
                    close(client_socket);
                    continue;
                }
                else
                {
                    cout << "Cache expired for " << cache_key << endl;
                    cache.erase(cache_it);
                }
            }

            cout << "Did not find in cache: " << cache_key << endl;
            cout << "Forwarding request to host: " << host << ":" << request_port << endl;

            // Adds X-Forwarded-For header
            req.headers["X-Forwarded-For"] = "127.0.0.1";

            // Rebuilds HTTP request string from HttpRequest struct
            string new_request = req.method + " " + path + " " + req.version + "\r\n";
            for (const auto &h : req.headers)
                new_request += h.first + ": " + h.second + "\r\n";
            new_request += "\r\n" + req.body;

            // Connects to the target host
            struct hostent *server = gethostbyname(host.c_str());
            if (!server)
            {
                cerr << "Couldn't connect to hostname: " << host << endl;
                close(client_socket);
                continue;
            }

            int target_socket = socket(AF_INET, SOCK_STREAM, 0);
            if (target_socket < 0)
            {
                perror("socket failed");
                close(client_socket);
                continue;
            }

            struct sockaddr_in target_addr;
            memset(&target_addr, 0, sizeof(target_addr));
            target_addr.sin_family = AF_INET;
            memcpy(&target_addr.sin_addr.s_addr, server->h_addr, server->h_length);
            target_addr.sin_port = htons(request_port);

            if (connect(target_socket, (struct sockaddr *)&target_addr, sizeof(target_addr)) < 0)
            {
                perror("connect failed");
                close(client_socket);
                close(target_socket);
                continue;
            }

            // Forwards the client's request to the target server
            send(target_socket, new_request.c_str(), new_request.size(), 0);

            // Reads response and relays back to browser
            string full_response;
            char response[8192];
            int resp_bytes;
            while ((resp_bytes = read(target_socket, response, sizeof(response))) > 0)
            {
                full_response.append(response, resp_bytes);
                send(client_socket, response, resp_bytes, 0);
            }

            cout << "Response forwarded back to client." << endl;

            if (is_200_ok(full_response))
            {
                int max_age = extract_max_age(full_response);
                if (max_age > 0)
                {
                    CacheEntry entry;
                    entry.response = full_response;
                    entry.cached_time = chrono::system_clock::now();
                    entry.max_age = max_age;
                    cache[cache_key] = entry;
                    cout << "Cached response for " << cache_key << " (max-age: " << max_age << "s)" << endl;
                }
            }

            close(target_socket);
            close(client_socket);
        }
    }
    close(server_socket);
}