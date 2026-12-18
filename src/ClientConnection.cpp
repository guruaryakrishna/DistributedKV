#include"ClientConnection.h"
#include<stdexcept>

using namespace std;

ClientConnection::ClientConnection(SOCKET clientsocket,StorageEngine &storageEngine)
:clientsocket(clientsocket),
storageEngine(storageEngine)
{
}

void sendAll(SOCKET clientsocket,const std::string& result)
{
    int totalSent = 0;
    int totalBytes = static_cast<int>(result.size());
    while(totalSent < totalBytes)
    {
        int bytesSent = send(
            clientsocket,
            result.c_str() + totalSent,
            totalBytes - totalSent,
            0
        );
    
        if(bytesSent == SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            throw runtime_error("Socket send failed: " + to_string(error));
        }
    
        if(bytesSent == 0)
        {
            throw runtime_error("Connection closed while sending");
        }
    
        totalSent += bytesSent;
    }
}

void ClientConnection::handleClient()
{
    char buffer[4096];
    getNextFrameResult frameResult;
    do
    {
        int bytesReceived=recv(
            clientsocket,
            buffer,
            sizeof(buffer),
            0
        );
        if(bytesReceived == 0)
        {
            closeConnection();
            throw runtime_error("Client disconnected");
        }
        if(bytesReceived == SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            throw runtime_error("Socket receive failed: " + to_string(error));
        }
        vector<char> receivedBytes(
            buffer,
            buffer + bytesReceived
        );
        messageFramer.addBytes(receivedBytes);
        frameResult=messageFramer.getNextFrame();
        if(frameResult.status == FrameStatus::COMPLETE)
        {
            std::string commandstr=FrameDecoder::decode(frameResult.frame);    
            ParseResult parseResult=Parser::parse(commandstr);

            if(!parseResult.get_success())
            {
                const std::optional<std::string> error_message=parseResult.get_error_message();
                throw std::runtime_error("Parsing failed : "+error_message.value_or("Unknown error"));
            }
            Command command=*parseResult.get_command();
            storageEngine.append(command);
            std::string result = storageEngine.execute(command);
            uint32_t value=result.size();
            std::vector<char> bytes(4);
            bytes[0]=static_cast<char>((value>>24)&0xFF);
            bytes[1]=static_cast<char>((value>>16)&0xFF);
            bytes[2]=static_cast<char>((value>>8)&0xFF);
            bytes[3]=static_cast<char>((value)&0xFF);
            std::string header="";
            for(int i=0;i<4;i++)
            {
                header.push_back(bytes[i]);
            }
            sendAll(clientsocket,header);
            sendAll(clientsocket,result);
        }
        if(frameResult.status == FrameStatus::FAILED)
        {
            throw runtime_error("Frame extraction failed");
        }
    } while (true);

}

void ClientConnection::closeConnection()
{
    closesocket(clientsocket);
}

ClientConnection::~ClientConnection() = default;