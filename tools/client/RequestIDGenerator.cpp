#include"RequestIDGenerator.h"
#include<rpc.h>
#include<stdexcept>

std::string RequestIDGenerator::generate()
{
    UUID uuid;
    RPC_STATUS status = UuidCreate(&uuid);
    if(status != RPC_S_OK && status != RPC_S_UUID_LOCAL_ONLY)
    {
        throw std::runtime_error("Failed to create UUID.");
    }
    RPC_CSTR uuidString = nullptr;
    status = UuidToStringA(&uuid, &uuidString);
    if(status!=RPC_S_OK)
    {
        throw std::runtime_error("Failed to convert UUID to string.");
    }
    std::string id(reinterpret_cast<char*>(uuidString));
    RpcStringFreeA(&uuidString);
    return id;
}