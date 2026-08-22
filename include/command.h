#pragma once
#include<string>
#include<optional>

#ifdef DELETE
#undef DELETE
#endif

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
        std::optional<std::string> Value;
        std::string RequestID;
    public:
        Command(CommandType command_type,
            const std::string& key,
            std::optional<std::string> value,
            const std::string& request_id);
        CommandType getCommandType() const;
        const std::string& getKey() const;
        const std::optional<std::string>& getValue() const;
        const std::string& getRequestID() const;
};