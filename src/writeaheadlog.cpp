#include"writeaheadlog.h"
#include<string>
#include<fstream>
#include<stdexcept>
#include<cstdint>

WriteAheadLog::WriteAheadLog(const std::string& filename):filename(filename)
{
    file.open(filename,std::ios::binary|std::ios::app);
    if(!file.is_open())
    {
        throw std::runtime_error("Failed to open WAL file.");
    }
}

WriteAheadLog::~WriteAheadLog()
{
    if(file.is_open())
    {
        file.close();
    }
}

void WriteAheadLog::appendUint32(std::vector<char> &bytes,uint32_t value)
{
    bytes.insert(
        bytes.end(),
        reinterpret_cast<const char*>(&value),
        reinterpret_cast<const char*>(&value)+sizeof(value)
    );
}

void WriteAheadLog::appendstring(std::vector<char>& bytes,const std::string& str)
{
    for(int i=0;i<str.length();i++)
    {
        bytes.push_back(str[i]);
    }
}

std::vector<char> WriteAheadLog::serializeWithValue(const Command& command)
{
    std::vector<char> bytes;
    uint8_t type=static_cast<uint8_t>(command.getCommandType());
    bytes.push_back(type);
    uint32_t keylength=command.getKey().size();
    uint32_t valuelength=command.getValue()->size();
    uint32_t requestIdlength=command.getRequestID().size();
    appendUint32(bytes,keylength);
    appendUint32(bytes,valuelength);
    appendUint32(bytes,requestIdlength);

    appendstring(bytes,command.getKey());
    appendstring(bytes,*command.getValue());
    appendstring(bytes,command.getRequestID());
    return bytes;
}

std::vector<char> WriteAheadLog::serializeWithoutValue(const Command& command)
{
    std::vector<char> bytes;
    uint8_t type=static_cast<uint8_t>(command.getCommandType());
    bytes.push_back(type);
    uint32_t keylength=command.getKey().size();
    uint32_t requestIdlength=command.getRequestID().size();

    appendUint32(bytes,keylength);
    appendUint32(bytes,requestIdlength);

    appendstring(bytes,command.getKey());
    appendstring(bytes,command.getRequestID());
    return bytes;
}

void WriteAheadLog::append(const Command& command)
{
    std::vector<char> bytes;
    switch(command.getCommandType())
    {
        case CommandType::SET:
            bytes=serializeWithValue(command);
            break;
        case CommandType::DELETE:
            bytes=serializeWithoutValue(command);
            break;
        default:
            throw std::runtime_error("Cannot write command to WAL");
            break;
    }
    file.write(bytes.data(),bytes.size());
    file.flush();
    if(!file)
    {
        throw std::runtime_error("Failed to write to WAL.");
    }
}