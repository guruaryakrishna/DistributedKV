#pragma once

#include<mutex>

#include"command.h"
#include"database.h"
#include"writeaheadlog.h"
#include"commandexecutor.h"

class StorageEngine
{
    private:
        DataBase dataBase;
        WriteAheadLog WAL;
        std::mutex storageMutex;
        CommandExecutor commandExecutor;
    public:
        explicit StorageEngine(const std::string& filename);
        std::string execute(const Command& command);
        void append(const Command& command);
        void replay();
};