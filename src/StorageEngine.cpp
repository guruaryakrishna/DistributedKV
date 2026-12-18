#include"StorageEngine.h"

StorageEngine::StorageEngine(const std::string& filename):dataBase(),WAL(filename),commandExecutor(dataBase,WAL)
{
}

void StorageEngine::append(const Command& command)
{
    if(command.getCommandType()==CommandType::SET || command.getCommandType()==CommandType::DELETE)
    {
        WAL.append(command);
    }
}

void StorageEngine::replay()
{
    std::vector<Command> commands=WAL.replay();
    for(Command command:commands)
    {
        commandExecutor.execute(command);
    }
}

std::string StorageEngine::execute(const Command& command)
{
    std::lock_guard<std::mutex> lock(storageMutex);
    return commandExecutor.execute(command);
}