#pragma once

#include<string>
#include<vector>
#include<cstdint>
#include"command.h"
#include"messageframer.h"

class FrameDecoder
{
    public:
        static std::string decode(const std::vector<char> &frame);
        static std::string getCommandString(const char &a);
};