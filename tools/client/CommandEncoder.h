#pragma once

#include<string>
#include<vector>

class CommandEncoder
{
    public:
        static std::vector<char> encode(const std::string& command,const std::string& requestID);
};