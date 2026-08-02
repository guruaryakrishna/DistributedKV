#include"commandexecutor.h"
#include"writeaheadlog.h"
#include"command.h"
#include"database.h"
#include<string>
#include<optional>

CommandExecutor::CommandExecutor(DataBase& database,WriteAheadLog& wal):database(database),wal(wal)
{
    this->database=database;
    this->wal=wal;
}

std::string CommandExecutor::executeSet(const std::string& key,const std::string& value)
{
    bool result=this->database.set(key,value);
    if(result) return "SUCCESS";
    return "FAIL";
}

std::string CommandExecutor::executeGet(const std::string& key) const
{
    std::optional<std::string> it=this->database.get(key);
    if(it==std::nullopt) return "Key not found";
    return *it;
}

std::string CommandExecutor::executeDelete(const std::string& key)
{
    bool result=this->database.remove(key);
    if(!result) return "Key not found";
    return "SUCCESS";
}

std::string CommandExecutor::execute(const Command& command)
{
    switch(command.getCommandType())
    {
        case CommandType::SET:
            return executeSet(command.getKey(),*command.getValue());
        case CommandType::GET:
            return executeGet(command.getKey());
        case CommandType::DELETE:
            return executeDelete(command.getKey());
    }
}