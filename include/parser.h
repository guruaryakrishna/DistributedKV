#pragma once
#include"parserresult.h"
#include"command.h"
#include<string>
#include<vector>

class Parser
{
    public:
        static ParseResult parse(const std::string& request);
    private:
        static std::vector<std::string> tokenizer(const std::string& request);
        static std::optional<CommandType> get_commandtype(const std::string& token);
        static bool validator(std::vector<std::string> &tokens);
};