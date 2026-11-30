#pragma once

#include"messageframer.h"
#include"FrameDecoder.h"
#include"winsock2.h"
#include"parser.h"
#include"command.h"
#include"commandexecutor.h"
#include"StorageEngine.h"

class ClientConnection
{
    private:
        SOCKET clientsocket;
        StorageEngine& storageEngine;
        MessageFramer messageFramer;
        CommandExecutor commandExecutor;
    public:
        ClientConnection(SOCKET clientsocket,StorageEngine &storageEngine);
        std::string handleClient();
        void closeConnection();
        ~ClientConnection();
};