/*
    Handles startup logic, parsing user input for port number
    and instantiates + starts the ProxyServer class.
*/

#include <iostream>
#include "ProxyServer.h"

using namespace std;

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        cerr << "Usage: " << argv[0] << " <port>" << endl;
        return 1;
    }
    // parse args, validate
    int port = stoi(argv[1]);
    ProxyServer proxy(port);
    proxy.run();
}
