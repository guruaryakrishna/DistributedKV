#include"messageframer.h"

void MessageFramer::addBytes(const std::vector<char>& bytes)
{
    buffer.insert(buffer.end(),bytes.begin(),bytes.end());
}

uint32_t MessageFramer::readUint32(const std::vector<char>& bytes,size_t offset)
{
    uint32_t ans=(static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset]))<<24)|
                 (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset+1]))<<16)|
                 (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset+2]))<<8)|
                 (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset+3])));
    return ans;
}

bool MessageFramer::checkLimits(uint32_t keylength,uint32_t valuelength,uint32_t requestidlength)
{
    if(keylength>MAX_KEY_SIZE) return false;
    if(valuelength>MAX_VALUE_SIZE) return false;
    if(requestidlength>MAX_REQUEST_ID_LENGTH) return false;
    if((keylength+valuelength+requestidlength)>MAX_FRAME_SIZE) return false;
    return true;
}

getNextFrameResult MessageFramer::getNextFrame()
{
    if(buffer.size()<13)
    {
        return {
            FrameStatus::WAITING,
            {}
        };
    }
    uint32_t key_length=readUint32(buffer,1);
    uint32_t value_length=readUint32(buffer,5);
    uint32_t requestIDlength=readUint32(buffer,9);
    if(!checkLimits(key_length,value_length,requestIDlength))
    {
        return{
            FrameStatus::FAILED,
            {}
        };
    }
    size_t frame_size=13ULL+key_length+value_length+requestIDlength;
    if(buffer.size()<frame_size)
    {
        return {
            FrameStatus::WAITING,
            {}
        };
    }
    std::vector<char> frame(buffer.begin(),buffer.begin()+frame_size);
    buffer.erase(buffer.begin(),buffer.begin()+frame_size);
    return {
        FrameStatus::COMPLETE,
        std::move(frame)
    };
}