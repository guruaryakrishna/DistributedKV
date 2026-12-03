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
    public:
        ClientConnection(SOCKET clientsocket,StorageEngine &storageEngine);
        void handleClient();
        void closeConnection();
        ~ClientConnection();
};