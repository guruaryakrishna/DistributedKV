#pragma once
#include<fstream>
#include<vector>
#include<string>
#include<cstdint>
#include"command.h"

class WriteAheadLog
{
    private:
        std::ofstream file;
        std::string filename;

        std::vector<char> serializeWithValue(const Command& command);
        std::vector<char> serializeWithoutValue(const Command& command);

        Command deserializeWithValue(std::ifstream& input);
        Command deserializeWithoutValue(std::ifstream& input);

        void appendUint32(std::vector<char> &bytes,uint32_t value);
        void appendstring(std::vector<char> &bytes,const std::string& str);

        uint32_t readUint32(std::ifstream& input);
        std::string readstring(std::ifstream& input,uint32_t length);

        bool validateRecord(std::ifstream &input,CommandType type);
    public:
        WriteAheadLog(const std::string& filename);
        void append(const Command& command);
        std::vector<Command> replay();
        ~WriteAheadLog();
};