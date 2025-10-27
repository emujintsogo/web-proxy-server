# HTTP Proxy Server

## Overview
A lightweight HTTP proxy server implemented in C++. The proxy listens for browser requests, forwards them to the target host, and returns the response.  

Responses with `Cache-Control: max-age` headers are cached and served directly until expiration.

## Build and Run
```bash
make
./proxy <port>
```
Example: 
```bash
./proxy 8080
```

## Usage 
Configure your browser to use localhost:<port> as an HTTP proxy.

Send requests through the browser. Responses will be logged and optionally cached.

## Notes

- Default cache expiration follows the max-age directive.
- Only HTTP/1.0 and HTTP/1.1 200 OK responses are cached.
