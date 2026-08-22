#pragma once
#include<string>
#ifndef SERVER_H
#define SERVER_H
#include<winsock2.h>

class Server
{
    private:
        SOCKET serversocket;
        int port;
        bool isRunning=false;
        int totalRequests=0;
        bool winsockinitialized=false;
    public:
        Server(int port);
        ~Server();
        void start();
        int getTotalRequests() const;
        std::string processRequest(const std::string& request) const;
};
#endif