#include"StorageEngine.h"

StorageEngine::StorageEngine(const std::string& filename):dataBase(),WAL(filename)
{
}

DataBase& StorageEngine::getDataBase()
{
    return this->dataBase;
}

WriteAheadLog& StorageEngine::getWAL()
{
    return this->WAL;
}