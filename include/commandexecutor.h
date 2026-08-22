#pragma once
#include<string>
#include"database.h"
#include"writeaheadlog.h"
#include"command.h"

class CommandExecutor
{
    private:
        DataBase& database;
        WriteAheadLog& wal;
        std::string executeSet(const std::string& key,const std::string& value);
        std::string executeGet(const std::string& key) const;
        std::string executeDelete(const std::string& key);
    public:
        CommandExecutor(DataBase& database,WriteAheadLog& wal);
        std::string execute(const Command& command);
};