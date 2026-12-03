#include"command.h"
#include<optional>

Command::Command(CommandType command_type,
            const std::string& key,
            std::optional<std::string> value,
            const std::string& request_id)
        {
            this->commandtype=command_type;
            this->Key=key;
            if(value!=std::nullopt) this->Value=value;
            this->RequestID=request_id;
        }

CommandType Command::getCommandType() const
{
    return this->commandtype;
}

const std::string& Command::getKey() const
{
    return this->Key;
}

const std::string& Command::getRequestID() const
{
    return this->RequestID;
}

const std::optional<std::string>& Command::getValue() const
{
    return this->Value;
}