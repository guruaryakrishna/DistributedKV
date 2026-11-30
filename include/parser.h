#pragma once

#include <string>
#include <vector>
#include <optional>
    
#include "parserresult.h"
#include "command.h"

class Parser
{
public:
    static ParseResult parse(const std::string& request);

private:
    static std::vector<std::string> tokenizer(const std::string& request);

    static std::optional<CommandType> get_commandtype(
        const std::string& token
    );

    static bool validator(std::vector<std::string>& tokens);
};
