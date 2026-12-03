#include<iostream>
#include"parserresult.h"
#include"server.h"
#include"command.h"
#include"commandexecutor.h"
#include"database.h"
#include"messageframer.h"
#include"parser.h"
#include"writeaheadlog.h"
using namespace std;

int main()
{
    cout<<"DISTRIBUTED KEY-VALUE STORE STARTED"<<endl;
    Server server(8080,"data.wal");
    server.start();
    return 0;
}