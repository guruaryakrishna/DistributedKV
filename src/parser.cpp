#include<iostream>
#include<cstddef>
#include<vector>
#include<string>
#include<optional>
#include<unordered_map>
#include<sstream>
#include"parser.h"
#include"command.h"
#include"parserresult.h"


std::optional<CommandType> Parser::get_commandtype(const std::string& token)
{
    static const std::unordered_map<std::string,CommandType> commandMap=
    {
        {"SET",CommandType::SET},
        {"GET",CommandType::GET},
        {"DELETE",CommandType::DELETE}
    };
    auto it=commandMap.find(token);// using auto because commandMap[token] wont work since it is const map 
    if(it!=commandMap.end()) return it->second;
    return std::nullopt;
}

std::vector<std::string> Parser::tokenizer(const std::string& request)
{
    std::vector<std::string> tokens;
    std::istringstream stream(request);//Treating string as input stream
    std::string token;
    while(stream>>token)//splits the string according to the spaces like cin
    {
        tokens.push_back(token);
    }
    return tokens;
}

ParseResult Parser::parse(const std::string &request)
{
    std::vector<std::string> tokens=tokenizer(request);
    if(tokens.size()>3)
    {
        std::string error_messages="Too many keywords.";
        return ParseResult(false,error_messages,std::nullopt);
    }
    if(tokens.size()<2)
    {
        std::string error_message="Too few arguments";
        return ParseResult(false,error_message,std::nullopt);
    }
    std::optional<CommandType> commandtype=get_commandtype(tokens[0]);
    if(commandtype==std::nullopt)
    {
        std::string error_message="No such Command type exist.";
        return ParseResult(false,error_message,std::nullopt);
    }
    static const std::unordered_map<CommandType,std::size_t> ValidateMap=
    {
        {CommandType::SET,3},
        {CommandType::GET,2},
        {CommandType::DELETE,2}
    };
    auto it=ValidateMap.find(*commandtype);
    if(it->second==tokens.size())
    {
        std::optional<std::string> value;
        std::string request_id="request1";
        if(tokens.size()>2)
        {
            value=tokens[2];
        }
        Command command(*commandtype,tokens[1],value,request_id);
        return ParseResult(true,std::nullopt,command);
    }
    else if(it->second > tokens.size())
    {
        std::string error_message="less number of keywords";
        return ParseResult(false,error_message,std::nullopt);
    }
    std::string error_message="more number of arguments";
    return ParseResult(false,error_message,std::nullopt);
}