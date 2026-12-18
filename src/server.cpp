#include<iostream>
#include<optional>
#include<stdexcept>
#include<winsock2.h>
#include<thread>
#include"server.h"
#include"parser.h"
#include"parserresult.h"

Server::Server(int port,const std::string& filename):serversocket(INVALID_SOCKET),port(port),winsockinitialized(false),storageEngine(filename)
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

    storageEngine.replay();

    std::cout<<"Server is listening on port "<<port<<std::endl;
    int count=1;
    while(true)
    {
        SOCKET clientsocket=accept(
            serversocket,
            nullptr,
            nullptr
        );
        if(clientsocket == INVALID_SOCKET)
        {
            int error = WSAGetLastError();
            std::cerr << "Accept failed: " << error << std::endl;
            continue;
        }
        std::cout<<"client "<<count<<" connected."<<std::endl;
        count++;
        std::thread clientThread(
            [this, clientsocket]()
            {
                try
                {
                    ClientConnection clientConnection(clientsocket, storageEngine);
                    clientConnection.handleClient();
                }
                catch(const std::exception& e)
                {
                    std::cerr << "Client error: " << e.what() << std::endl;
                    closesocket(clientsocket);
                }
            }
        );
        
        clientThread.detach();
    }
}

std::string Server::processRequest(const std::string& request) const
{
    ParseResult parseresult=Parser::parse(request);
    if(!parseresult.get_success())
    {
        return parseresult.get_error_message().value_or("Parse failed");
    }
    return "Request Parsed Successfully ";
}