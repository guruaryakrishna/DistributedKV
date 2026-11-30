#pragma once

#include"database.h"
#include"writeaheadlog.h"

class StorageEngine
{
    private:
        DataBase dataBase;
        WriteAheadLog WAL;
    public:
        explicit StorageEngine(const std::string& filename);
        DataBase& getDataBase();
        WriteAheadLog& getWAL();
};