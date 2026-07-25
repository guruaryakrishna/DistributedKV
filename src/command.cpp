#include"command.h"

Command::Command(CommandType command_type,
            const std::string& key,
            const std::string& value,
            const std::string& request_id)
        {
            this->commandtype=command_type;
            this->Key=key;
            this->Value=value;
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
const std::string& Command::getValue() const
{
    return this->Value;
}