#pragma once
#include<vector>
#include<string>
#include"command.h"

class WriteAheadLog
{
    private:
        std::ofstream file;
        std::string filename;
        std::vector<char> serialize(const Command& command);
        Command deserialize(const std::string& )
    public:
        WriteAheadLog(const std::string& filename);
        bool append(const Command& command);
        std::vector<Command> replay();
        ~WriteAheadLog();
}