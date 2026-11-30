#pragma once
#include<string>
#ifndef SERVER_H
#define SERVER_H
#include<winsock2.h>
#include"StorageEngine.h"
#include"ClientConnection.h"

class Server
{
    private:
        SOCKET serversocket;
        int port;
        bool isRunning=false;
        int totalRequests=0;
        bool winsockinitialized=false;
        StorageEngine storageEngine;
    public:
        Server(int port,const std::string& filename);
        ~Server();
        void start();
        int getTotalRequests() const;
        std::string processRequest(const std::string& request) const;
};
#endif