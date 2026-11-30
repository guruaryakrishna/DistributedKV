#include<optional>
#include<unordered_map>
#include"database.h"

bool DataBase::set(const std::string& key,const std::string& value)
{
    if(data[key]==value) return false;
    data[key]=value;
    return true;
}

std::optional<std::string> DataBase::get(const std::string& key) const
{
    auto it=data.find(key);
    if(it!=data.end())
    {
        return it->second;
    }
    return std::nullopt;
}

bool DataBase::remove(const std::string& key)
{
    if(data.find(key)==data.end()) return false;
    data.erase(key);
    return true;
}