#include<iostream>
#include<fstream>
#include<dirent.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<unistd.h>
#include<string.h>
#include<utime.h>
#include<vector>
using namespace std;

#define constNum 68 //除了filename项以外的backupsInfo结构体所占有的Byte数， logLength-constNum==strlen(fileName)

struct BackupsInfo//备份信息
{
    char fileName[256];
    int logLength;//结构体的Byte数
    struct stat info;
    int direntNum;
};

string source_dir="./";//备份源
string dst_dir="./";
string backupFilePos="./";

vector<BackupsInfo> backups;

int init(string path,char type);

//              压缩
int compress();

int compressBackupsInfoInit();
int getCatelogInfo(const string dirPath);//获取目录项信息

int generateBackupFile();
int generateHeadTable();
int dataSave();
string getNewFilePath(string& nowPath);


//              解压缩
int decompress();
off_t getHeadTable();
int datadivide(off_t  off);
int  StructuralRestoration(string filePath,int i);


int main(int argc,char*argv[])
{
    if(strcmp(argv[1],"-c")==0)
    {
        init(argv[2],'0');
        if(argc>3)
        {
            init(argv[3],'1');
        }
        compress();
    }
    else if(strcmp(argv[1],"-d")==0)
    {
        init(argv[2],'2');
        init(argv[3],'1');
        decompress();
    }
    else
    {
        printf("err");
        exit(-1);
    }
    //compress();
    //decompress();
    return 0;
}

int init(string path,char type)
{
    struct stat buf;
    stat(path.c_str(),&buf);
    if((buf.st_mode&S_IFMT)==__S_IFDIR)
    {
        DIR *Dptr=opendir(path.c_str());
        if (Dptr==NULL)
        {
            cout<<"目录打开失败"<<endl;
            exit(-1);
        }
        if(path.back()=='/')
        {
            path=path.substr(0,path.size()-1);
        }
        
    }
    switch (type)
    {
    case '0':source_dir=path.c_str();break;
    case '1':dst_dir=path.c_str();break;
    case '2':backupFilePos=path.c_str();break;   
    default:
        break;
    }
    return 0;
}

int compress()
{
    compressBackupsInfoInit();
    generateBackupFile();
    return 0;
}

int compressBackupsInfoInit()
{
    BackupsInfo *head=new BackupsInfo;
    string headName=source_dir;
    int pos=headName.rfind('/');
    stat(source_dir.c_str(),&head->info);
    headName=headName.substr(pos+1,headName.size()-pos-1);
    strcpy(head->fileName,headName.c_str());
    head->logLength=headName.size()+constNum;
    backups.push_back(*head);
    int a=getCatelogInfo(source_dir);
    backups[0].direntNum=a;
    return 0;
}

int getCatelogInfo(const string dirPath)
{
    DIR *Dptr=opendir(dirPath.c_str());
    dirent *dptr;
    int direntCount=0;   
    while ((dptr=readdir(Dptr))!=NULL)
    {
        if(strcmp(dptr->d_name,"..")==0||strcmp(dptr->d_name,".")==0)continue;//过滤“..”上一级目录和“.”本目录      
        direntCount++;//记录目录项个数
        struct stat buf;
        string file_path;
        file_path=dirPath+"/"+dptr->d_name;
        stat(file_path.c_str(),&buf);//获取备份信息
        BackupsInfo *backupInfo=new BackupsInfo;
        strcpy(backupInfo->fileName,dptr->d_name);
        backupInfo->info=buf;
        backupInfo->direntNum=0;
        backupInfo->logLength=constNum+strlen(dptr->d_name);
        backups.push_back(*backupInfo);       
        //判断是否为目录文件
        if((backupInfo->info.st_mode&S_IFMT)==__S_IFDIR)
        {
            int pos=backups.size()-1;
            backups[pos].direntNum=getCatelogInfo(file_path);
        }
        
    }
    
    closedir(Dptr);
    return direntCount;//返回目录项数目
}

int generateBackupFile()
{
    generateHeadTable();
    dataSave();

    return 0;
}

int generateHeadTable()
{
    int num_log=backups.size();
    string file_path=backupFilePos;
    
    file_path=file_path+backups[0].fileName+".txt";
    ofstream backupFile(file_path,ios::binary);
    backupFile.write(reinterpret_cast<const char*>(&num_log),sizeof(num_log));
    for (size_t i = 0; i <backups.size(); i++)
     {
        backupFile.write(reinterpret_cast<const char*>(&backups[i].direntNum),sizeof(int));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].logLength),sizeof(int));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].fileName),sizeof(char)*(backups[i].logLength-constNum));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_dev),sizeof(dev_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_mode),sizeof(mode_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_nlink),sizeof(nlink_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_uid),sizeof(uid_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_gid),sizeof(gid_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_size),sizeof(off_t));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_atime),sizeof(backups[i].info.st_atime));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_mtime),sizeof(backups[i].info.st_mtime));
        backupFile.write(reinterpret_cast<const char*>(&backups[i].info.st_ctime),sizeof(backups[i].info.st_ctime));
    }
    backupFile.close();
    return 0;
}
int dataSave()
{
    string dirPath=source_dir;
    int strpos=dirPath.rfind('/');
    dirPath=dirPath.substr(0,strpos);
    string filePath;
    string backupsFile_path=backupFilePos;
    backupsFile_path=backupsFile_path+"/"+backups[0].fileName+".txt";
    ofstream in;
    in.open(backupsFile_path,ios::app|ios::binary);
    for (size_t i = 0; i < backups.size(); i++)
    {        
        filePath=getNewFilePath(dirPath);
        if ((backups[i].info.st_mode&__S_IFMT)==__S_IFDIR)//是否为目录文件
        {
            /* code */continue; 
        }
        ifstream    out(filePath,ios::binary);
        in<<out.rdbuf();
        out.close();
    }   
    in.close();
    return 0;
}

string getNewFilePath(string& nowPath)
{
    static int i=0;
    static vector<int>pos_stack;
    static vector<int>num_stack;
    string new_filePath=nowPath;
    if ((backups[i].info.st_mode&__S_IFMT)==__S_IFDIR)
    {
        /* code */
        nowPath+=string("/")+backups[i].fileName;
        pos_stack.push_back(i);
        num_stack.push_back(0);
        i++;
        return nowPath;//当解压时有用
    }
    new_filePath+=string("/")+backups[i].fileName;
    //
    num_stack.back()++;
    if(num_stack.back()>backups[pos_stack.back()].direntNum)
    {
        int strpos=nowPath.rfind('/');
        nowPath=nowPath.substr(0,strpos);
        pos_stack.pop_back();
        num_stack.pop_back();
    }
    i++;
    return new_filePath;
}

int decompress()
{
    off_t off;
    off=getHeadTable();
    datadivide(off);
    return 0;
}
off_t  getHeadTable()
{
    ifstream out(backupFilePos,ios::binary);
    int num_log;
    out.read(reinterpret_cast<char*>(&num_log),sizeof(int));
    off_t offset=4;
    for (size_t i = 0; i < num_log; i++)
    {
        /* code */
        BackupsInfo * backupsInfo=new  BackupsInfo{};
        //char buf[255];
        out.read(reinterpret_cast<char*>(&backupsInfo->direntNum),sizeof(int));
        out.read(reinterpret_cast<char*>(&backupsInfo->logLength),sizeof(int));
        out.read(reinterpret_cast<char*>(&backupsInfo->fileName),sizeof(char)*(backupsInfo->logLength-constNum));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_dev),sizeof(dev_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_mode),sizeof(mode_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_nlink),sizeof(nlink_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_uid),sizeof(uid_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_gid),sizeof(gid_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_size),sizeof(off_t));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_atime),sizeof(backupsInfo->info.st_atime));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_mtime),sizeof(backupsInfo->info.st_mtime));
        out.read(reinterpret_cast<char*>(&backupsInfo->info.st_ctime),sizeof(backupsInfo->info.st_ctime));        
        backups.push_back(*backupsInfo);
        offset+=backups.back().logLength;
    }
    out.close();
    return offset;
}
int  datadivide(off_t  off)
{
    string path=dst_dir;
    string filePath;
    ifstream out(backupFilePos,ios::binary);
    out.seekg(off);
    for (size_t i = 0; i < backups.size(); i++)
    {
        filePath=getNewFilePath(path);
         //判断是否为目录文件
        if((backups[i].info.st_mode&S_IFMT)==__S_IFDIR)
        {          
            mkdir(filePath.c_str(),backups[i].info.st_mode);
            StructuralRestoration(filePath,i);
            continue;
        }
        //普通文件
        ofstream in(filePath.c_str(),ios::binary);
        off_t count=0;
        char buffer[1024];
        while (count+1024<=backups[i].info.st_size)
        {
            /* code */
            out.read(buffer,1024);
            in.write(buffer,1024);
            count+=1024;
        }
            out.read(buffer,backups[i].info.st_size%1024);
            in.write(buffer,backups[i].info.st_size%1024);
        in.close();
        StructuralRestoration(filePath,i);
    }
    out.close();
    return 0;
}
int  StructuralRestoration(string filePath,int i)
{
    struct stat buf;
    stat(filePath.c_str(),&buf);
    //所有者
    if(buf.st_uid!=backups[i].info.st_uid||buf.st_gid!=backups[i].info.st_gid)
    {
        chown(filePath.c_str(),backups[i].info.st_uid,backups[i].info.st_gid);
    }
    //权限
    if(buf.st_mode!=backups[i].info.st_mode)
    {
        chmod(filePath.c_str(),backups[i].info.st_mode);
    }
    //文件时间 
    if(buf.st_atime!=backups[i].info.st_atime||buf.st_mtime!=backups[i].info.st_mtime)
    {
        utimbuf ftime;
        ftime.actime=backups[i].info.st_atime;
        ftime.modtime=backups[i].info.st_mtime;
        utime(filePath.c_str(),&ftime);
    }
    return 0;
}