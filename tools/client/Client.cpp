#include<winsock2.h>
#include<ws2tcpip.h>

#include<iostream>
#include<string>
#include<vector>
#include<stdexcept>
#include<cstdint>

#include"CommandEncoder.h"
#include"RequestIDGenerator.h"

void sendAll(SOCKET socket,const std::vector<char>& data)
{
    size_t total_sent=0;
    while(total_sent<data.size())
    {
        int sent=send(
            socket,
            data.data()+total_sent,
            static_cast<int>(data.size()-total_sent),
            0
        );
        if(sent==SOCKET_ERROR)
        {
            throw std::runtime_error("Failed to send data.");
        }
        if(sent==0)
        {
            throw std::runtime_error("Connection closed while sending.");
        }
        total_sent+=sent;
    }
}

void recvAll(SOCKET socket,char* buffer,size_t length)
{
    size_t totalReceived=0;
    while(totalReceived<length)
    {
        int received=recv(
            socket,
            buffer+totalReceived,
            static_cast<int>(length-totalReceived),
            0
        );
        if(received==SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            throw std::runtime_error(
                "Socket receive failed: " + std::to_string(error)
            );
        }
        if(received==0)
        {
            throw std::runtime_error("Server disconnected.");
        }
        totalReceived+=received;
    }
}

int main()
{
    WSADATA wsaData;
    if(WSAStartup(MAKEWORD(2,2),&wsaData)!=0)
    {
        throw std::runtime_error("Winsock initialization failed.");
    }
    SOCKET clientSocket=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(clientSocket==INVALID_SOCKET)
    {
        WSACleanup();
        throw std::runtime_error("Socket creation failed.");
    }
    sockaddr_in serverAddress{};
    
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);

    if(inet_pton(AF_INET, "127.0.0.1", &serverAddress.sin_addr) != 1)
    {
        closesocket(clientSocket);
        WSACleanup();
        throw std::runtime_error("Invalid server IP address.");
    }

    if (connect(clientSocket,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)) == SOCKET_ERROR)
    {
        closesocket(clientSocket);
        WSACleanup();
        throw std::runtime_error("Connection failed");
    }

    std::string command;
    while(true)
    {
        std::cout<<"KV> ";
        if(!std::getline(std::cin,command))
        {
            break;
        }
        if(command=="exit"||command=="EXIT")
        {
            break;
        }
        std::string id=RequestIDGenerator::generate();
        std::vector<char> bytes=CommandEncoder::encode(command,id);
        sendAll(clientSocket,bytes);
        char header[4];
        recvAll(clientSocket, header, 4);
        uint32_t responseLength =
            (static_cast<uint32_t>(static_cast<unsigned char>(header[0])) << 24) |
            (static_cast<uint32_t>(static_cast<unsigned char>(header[1])) << 16) |
            (static_cast<uint32_t>(static_cast<unsigned char>(header[2])) << 8)  |
            (static_cast<uint32_t>(static_cast<unsigned char>(header[3])));
        std::string response(responseLength, '\0');

        if(responseLength > 0)
        {
            recvAll(clientSocket, response.data(), responseLength);
        }
        
        std::cout << response << '\n';
    }
    closesocket(clientSocket);
    WSACleanup();
}