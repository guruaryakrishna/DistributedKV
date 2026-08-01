#include<iostream>
#include<optional>
#include"server.h"
#include"parser.h"
#include"parserresult.h"

Server::Server()=default;
int& Server::getTotalRequests() const
{
    return totalRequests;
}
void Server::start()
{
    isRunning=true;
    std::cout<<"Server started ";
    while(isRunning)
    {
        std::string request;
        std::getline(std::cin,request);
        std::string result=processRequest(request);
        std::cout<<result;
        totalRequests++;
    }
}
std::string Server::processRequest(const std::string& request) const
{
    ParseResult parseresult=Parser::parse(request);
    if(!parseresult.get_success())
    {
        return *parseresult.get_error_message();
    }
    return "Request Parsed Successfully ";
}