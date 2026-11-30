#include"ClientConnection.h"
#include<stdexcept>

using namespace std;

ClientConnection::ClientConnection(SOCKET clientsocket,StorageEngine &storageEngine)
:clientsocket(clientsocket),
storageEngine(storageEngine),
commandExecutor(storageEngine.getDataBase(),storageEngine.getWAL())
{
}

std::string ClientConnection::handleClient()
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
            break;
        }

        if(frameResult.status == FrameStatus::FAILED)
        {
            throw runtime_error("Frame extraction failed");
        }
    } while (frameResult.status==FrameStatus::WAITING);

    std::string commandstr=FrameDecoder::decode(frameResult.frame);    
    ParseResult parseResult=Parser::parse(commandstr);

    if(!parseResult.get_success())
    {
        const std::optional<std::string> error_message=parseResult.get_error_message();
        throw std::runtime_error("Parsing failed : "+error_message.value_or("Unknown error"));
    }

    Command command=*parseResult.get_command();
    std::string result=this->commandExecutor.execute(command);
    closeConnection();
    return result;
}

void ClientConnection::closeConnection()
{
    closesocket(clientsocket);
}