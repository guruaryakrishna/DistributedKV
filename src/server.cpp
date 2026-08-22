#include<iostream>
#include<optional>
#include<winsock2.h>
#include"server.h"
#include"parser.h"
#include"parserresult.h"

Server::Server(int port):serversocket(INVALID_SOCKET),port(port),winsockinitialized(false)
{
}
Server::~Server()
{
    if(serversocket!=INVALID_SOCKET)
    {
        closesocket(serversocket);
    }
    if(winsockinitialized) 
    {
        WSACleanup();
        winsockinitialized=false;
    }
}
int Server::getTotalRequests() const
{
    return totalRequests;
}
void Server::start()
{
    WSADATA WSAData;
    int result=WSAStartup(
        MAKEWORD(2,2),
        &WSAData
    );
    if(result!=0)
    {
        throw std::runtime_error("WSA startup failed.");
    }
    winsockinitialized=true;
    serversocket=socket(
        AF_INET,
        SOCK_STREAM,
        0
    );
    if(serversocket==INVALID_SOCKET)
    {
        throw std::runtime_error("Socket creation failed.");
    }
    sockaddr_in serveraddress{};
    serveraddress.sin_family=AF_INET;
    serveraddress.sin_port=htons(port);
    serveraddress.sin_addr.s_addr=INADDR_ANY;
    result=bind(
        serversocket,
        reinterpret_cast<sockaddr*>(&serveraddress),
        sizeof(serveraddress)
    );
    if(result==SOCKET_ERROR)
    {
        throw std::runtime_error("Binding failed.");
    }
    result=listen(
        serversocket,
        SOMAXCONN
    );
    if(result==SOCKET_ERROR)
    {
        throw std::runtime_error("Listening failed.");
    }
    std::cout<<"Server is listening on port "<<port<<std::endl;
    SOCKET clientsocket=accept(
        serversocket,
        nullptr,
        nullptr
    );
    if(clientsocket==INVALID_SOCKET)
    {
        throw std::runtime_error("Accept failed.");
    }
    std::cout<<"client connected.";
    closesocket(clientsocket);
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