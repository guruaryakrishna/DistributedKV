#include"StorageEngine.h"

StorageEngine::StorageEngine(const std::string& filename):dataBase(),WAL(filename),commandExecutor(dataBase,WAL)
{
}

std::string StorageEngine::execute(const Command& command)
{
    std::lock_guard<std::mutex> lock(storageMutex);
    return commandExecutor.execute(command);
}