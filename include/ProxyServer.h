#ifndef PROXY_SERVER_H
#define PROXY_SERVER_H

class ProxyServer
{
private:
    int port;

public:
    ProxyServer(int port_num);

    void run() const;
};

#endif