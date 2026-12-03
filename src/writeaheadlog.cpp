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
    bytes.push_back(static_cast<char>((value >> 24) & 0xFF));
    bytes.push_back(static_cast<char>((value >> 16) & 0xFF));
    bytes.push_back(static_cast<char>((value >> 8) & 0xFF));
    bytes.push_back(static_cast<char>(value & 0xFF));
}

void WriteAheadLog::appendstring(std::vector<char>& bytes,const std::string& str)
{
    bytes.insert(bytes.end(),str.begin(),str.end());
}

std::vector<char> WriteAheadLog::serializeWithValue(const Command& command)
{
    std::vector<char> bytes;
    uint8_t type=static_cast<uint8_t>(command.getCommandType());
    bytes.push_back(type);
    std::string value=command.getValue().value_or("");
    uint32_t keylength=command.getKey().size();
    uint32_t valuelength=value.size();
    uint32_t requestIdlength=command.getRequestID().size();
    appendUint32(bytes,keylength);
    appendUint32(bytes,valuelength);
    appendUint32(bytes,requestIdlength);

    appendstring(bytes,command.getKey());
    appendstring(bytes,value);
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

uint32_t WriteAheadLog::readUint32(std::ifstream& input)
{
    uint32_t value=0;
    for(int i=3;i>=0;i--)
    {
        unsigned char byte;
        input.read(reinterpret_cast<char*>(&byte),1);
        if(!input)
        {
            throw std::runtime_error("Cant read the input.");
        }
        value=value|((static_cast<uint32_t>(byte))<<(8*i));
    }
    return value;
}

std::string WriteAheadLog::readstring(std::ifstream& input,uint32_t length)
{
    std::string value(length,'\0');
    input.read(&value[0],length);
    if(!input)
    {
        throw std::runtime_error("Cant read the input.");
    }
    return value;
}

Command WriteAheadLog::deserializeWithValue(std::ifstream& input)
{
    uint8_t commandtype=0;
    if(!input)
    {
        throw std::runtime_error("Failed to read input");
    }
    input.read(reinterpret_cast<char*>(&commandtype),sizeof(commandtype));
    uint32_t keylen=readUint32(input);
    uint32_t valuelen=readUint32(input);
    uint32_t requestidlen=readUint32(input);
    std::string key=readstring(input,keylen);
    std::string value=readstring(input,valuelen);
    std::string requestid=readstring(input,requestidlen);
    return Command(static_cast<CommandType>(commandtype),key,value,requestid);
}

Command WriteAheadLog::deserializeWithoutValue(std::ifstream& input)
{
    uint8_t commandtype=0;
    if(!input)
    {
        throw std::runtime_error("Failed to read input");
    }
    input.read(reinterpret_cast<char*>(&commandtype),sizeof(commandtype));
    uint32_t keylen=readUint32(input);
    uint32_t requestidlen=readUint32(input);
    std::string key=readstring(input,keylen);
    std::string requestid=readstring(input,requestidlen);
    return Command(static_cast<CommandType>(commandtype),key,std::nullopt,requestid);
}

std::vector<Command> WriteAheadLog::replay()
{
    std::vector<Command> ans;
    std::ifstream file(filename,std::ios::binary|std::ios::ate);
    if(!file.is_open()) return ans;
    std::streampos size=file.tellg();
    if(size==std::streampos(-1))
    {
        throw std::runtime_error("Invalid position by WAL");
    }
    file.seekg(0,std::ios::beg);
    if(!file)
    {
        throw std::runtime_error("Failed to seek to beggining of WAL.");
    }


    std::streampos currpos;
    while(true)
    {
        currpos=file.tellg();

        if(currpos==std::streampos(-1))
        {
            throw std::runtime_error("Invalid position by WAL");
        }
        if(currpos>=size)
        {
            break;
        }

        uint8_t commandtype=0;
        file.read(reinterpret_cast<char*>(&commandtype),sizeof(commandtype));
        if(!file)
        {
            throw std::runtime_error("Failed to read command type from the WAL.");
        }

        file.seekg(-static_cast<std::streamoff>(sizeof(commandtype)),std::ios::cur);
        if(!file)
        {
            throw std::runtime_error("Failed to seek backward in WAL.");
        }

        if(static_cast<CommandType>(commandtype)==CommandType::SET)
        {
            ans.push_back(deserializeWithValue(file));
        }
        else if(static_cast<CommandType>(commandtype)==CommandType::DELETE)
        {
            ans.push_back(deserializeWithoutValue(file));
        }
        else
        {
            throw std::runtime_error("Invalid command in WAL.");
        }
    }
    return ans;
}

bool WriteAheadLog::validateRecord(std::ifstream &input,CommandType type)
{
    if(type==CommandType::SET)
    {
        std::streampos current=input.tellg();
        if(current==std::streampos(-1))
        {
            throw std::runtime_error("Failed to find the position.");
        }
        input.seekg(0,std::ios::end);
        if(!input)
        {
            throw std::runtime_error("Failed to seek forward.");
        }
        std::streampos end=input.tellg();
        if(end==std::streampos(-1))
        {
            throw std::runtime_error("Failed to find the end position.");
        }
        std::streampos remaining=end-current;
        input.seekg(current,std::ios::beg);
        if(!input)
        {
            throw std::runtime_error("Failed to seek backward.");
        }
    }
    return true;
}