#include<iostream>
#include<filesystem>
#include"parserresult.h"
#include"server.h"
#include"command.h"
#include"commandexecutor.h"
#include"database.h"
#include"messageframer.h"
#include"parser.h"
#include"writeaheadlog.h"
using namespace std;

#ifndef KV_DATA_DIR
#define KV_DATA_DIR "data"
#endif

int main()
{
    cout<<"DISTRIBUTED KEY-VALUE STORE STARTED"<<endl;

    std::filesystem::path dataDirectory(KV_DATA_DIR);
    std::filesystem::create_directories(dataDirectory);

    std::filesystem::path walPath = dataDirectory / "data.wal";
    cout<<"Using WAL file: "<<walPath.string()<<endl;

    Server server(8080,walPath.string());
    server.start();
    return 0;
}