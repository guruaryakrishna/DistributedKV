#pragma once
#include<string>

class Server
{
    private:
        bool isRunning=false;
        int totalRequests=0;
    public:
        Server();
        void start();
        int& getTotalRequests() const;
        std::string processRequest(const std::string& request) const;
};