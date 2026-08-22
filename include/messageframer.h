#pragma once
#include<vector>
#include<cstdint>
#include<optional>

enum class FrameStatus
{
    FAILED,
    COMPLETE,
    WAITING
};

struct getNextFrameResult
{
    FrameStatus status;
    std::vector<char> frame;
};

class MessageFramer
{
    private:
        std::vector<char> buffer;
        static constexpr uint32_t MAX_KEY_SIZE=1024*1024;
        static constexpr uint32_t MAX_VALUE_SIZE=10*1024*1024;
        static constexpr uint32_t MAX_REQUEST_ID_LENGTH=64;
        static constexpr uint32_t MAX_FRAME_SIZE=12*1024*1024;
        uint32_t readUint32(const std::vector<char>& bytes,size_t offset);
        bool checkLimits(uint32_t keylength,uint32_t valuelength,uint32_t requestidlength);
    public:
        void addBytes(const std::vector<char>& bytes);
        getNextFrameResult getNextFrame();
};