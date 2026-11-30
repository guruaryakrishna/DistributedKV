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
        ParseResult(
            bool success,
            std::optional<std::string> error_message,
            std::optional<Command> command
        ):success(success),error_message(std::move(error_message)),command(std::move(command))
        {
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