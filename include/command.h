#pragma once
#include<string>

enum class CommandType
{
    SET,
    GET,
    DELETE
};

class Command
{
    private:
        CommandType commandtype;
        std::string Key;
        std::string Value;
        std::string RequestID;
    public:
        Command(CommandType command_type,
            const std::string& key,
            const std::string& value,
            const std::string& request_id);
        CommandType getCommandType() const;
        const std::string& getKey() const;
        const std::string& getValue() const;
        const std::string& getRequestID() const;
};