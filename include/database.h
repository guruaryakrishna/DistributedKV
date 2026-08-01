#pragma once
#include<string>
#include<optional>
#include<unordered_map>

class DataBase
{
    private:
        std::unordered_map<std::string,std::string> data;
    public:
        bool set(const std::string& key,const std::string& value);
        std::optional<std::string> get(const std::string& key) const;
        bool remove(const std::string& key);
};