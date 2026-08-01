#pragma once
#include"command.h"
#include<optional>

class ParseResult
{
    private:
        bool success;
        std::optional<std::string> error_message;
        std::optional<Command> command;
    public:
        ParseResult(bool success,const std::optional<std::string> error_message,std::optional<Command> command)
        {
            this->success=success;
            if(error_message!=std::nullopt) this->error_message=error_message;
            this->command=command;
        }
        bool get_success() const
        {
            return success;
        }
        const std::optional<std::string>& get_error_message() const
        {
            return error_message;
        }
        const std::optional<Command>& get_command() const
        {
            return command;
        }
};