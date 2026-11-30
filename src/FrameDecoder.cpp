#include"FrameDecoder.h"
#include<unordered_map>

std::string FrameDecoder::getCommandString(const char& a)
{
    CommandType commandType=static_cast<CommandType>(
        static_cast<unsigned char>(a)
    );
    static const std::unordered_map<CommandType,std::string> map={
        {CommandType::SET,"SET"},
        {CommandType::GET,"GET"},
        {CommandType::DELETE,"DELETE"}
    };
    auto it=map.find(commandType);
    if(it!=map.end()) return it->second;
    return "INVALID";
}

std::string FrameDecoder::decode(const std::vector<char>& frame)
{
    std::string result="";
    result+=getCommandString(frame[0]);
    uint32_t key_length=MessageFramer::readUint32(frame,1);
    uint32_t value_length=MessageFramer::readUint32(frame,5);
    uint32_t requestIDlength=MessageFramer::readUint32(frame,9);
    size_t key_start=13;
    size_t value_start=13+key_length;
    size_t request_id_start=value_start+value_length;
    std::string key(frame.begin()+key_start,frame.begin()+value_start);
    std::string value(frame.begin()+value_start,frame.begin()+request_id_start);
    std::string request_id(frame.begin()+request_id_start,frame.end());
    result+=" "+key;
    result+=" "+value;
    return result;
}