#include"CommandEncoder.h"
#include"command.h"
#include<unordered_map>
#include<stdexcept>
#include<cstdint>
#include<sstream>

void appendUint32(std::vector<char>& bytes, uint32_t value)
{
    bytes.push_back(static_cast<char>((value >> 24) & 0xFF));
    bytes.push_back(static_cast<char>((value >> 16) & 0xFF));
    bytes.push_back(static_cast<char>((value >> 8) & 0xFF));
    bytes.push_back(static_cast<char>(value & 0xFF));
}

std::vector<char> CommandEncoder::encode(const std::string& command,const std::string& requestID)
{
    std::vector<char> result;
    static const std::unordered_map<std::string,CommandType> map={
        {"SET",CommandType::SET},
        {"GET",CommandType::GET},
        {"DELETE",CommandType::DELETE}
    };
    std::istringstream iss(command);
    std::string word;
    std::vector<std::string> words;
    while(iss>>word)
    {
        words.push_back(word);
    }
    if(words.size()>3||words.size()<2)
    {
        throw std::runtime_error("Invalid command");
    }
    auto it=map.find(words[0]);
    if(it==map.end())
    {
        throw std::runtime_error("Invalid command");
    }
    result.push_back(static_cast<char>(it->second));
    if(words[1].size()>UINT32_MAX||requestID.size()>UINT32_MAX||(words.size()>2&&words[2].size()>UINT32_MAX))
    {
        throw std::runtime_error("Feild too large.");
    }
    uint32_t keylength=words[1].size();
    uint32_t valuelength=words.size()>2?words[2].size():0;
    uint32_t requestIdlength=requestID.size();
    appendUint32(result,keylength);
    appendUint32(result,valuelength);
    appendUint32(result,requestIdlength);
    result.insert(result.end(),words[1].begin(),words[1].end());
    if(words.size()>2) result.insert(result.end(),words[2].begin(),words[2].end());
    result.insert(result.end(),requestID.begin(),requestID.end());
    return result;
}