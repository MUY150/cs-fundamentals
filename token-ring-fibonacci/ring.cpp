#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pthread.h>
#include <semaphore.h>
#include<vector>
#include<iostream>
using namespace std;
#define MAX_FIB 100
#define goal 10
enum TASK
{
    calculate,
    deliver,
    godeath
};

enum DEST
{   
    dest,
    one,
    two,
    all
};


typedef struct message
{
    TASK type;
    int task;
    int result;
    DEST Dest;
    int lifetime;
}message;


typedef struct threadFargs
{
    int pipe_out;
    sem_t &sem;
}ThreadFargs;
int fibonacci[MAX_FIB] = {0}; // 初始化斐波那契数组

void killAll(int pipe_out)
{
    message T;
    T.type=godeath;
    T.task=-1;
    T.result=-1;
    T.Dest=all;
    T.lifetime=3;
    write(pipe_out,&T,sizeof(message));//发送结束命令
    cout<<"fibonacci["<<goal<<"]="<<fibonacci[goal]<<endl;
}


vector<int> tasks;
// 子进程计算斐波那契数
int F(int pipe_out)
{
// 如果任务是计算斐波那契数
    for(int i=tasks.size()-1;i>=0;i--)
    {
        int target=tasks[i];
        int flag=1;
        if(target<2)
        {
            if(target==goal)killAll(pipe_out);
            tasks.erase(tasks.begin()+i);  
        }
        if (fibonacci[target] < 0) {//需要计算
            if(fibonacci[target-1]<0)
            {
                if(fibonacci[target-1]==-1)//第一次算
                {
                    message T;
                    T.type=calculate;
                    T.task=target-1;
                    T.result=-1;
                    T.Dest=one;
                    T.lifetime=1;
                    write(pipe_out,&T,sizeof(message));//让下一个进程计算F【n-1】
                    fibonacci[target-1]=-2;//-2表示这个任务未完成但任务已经交给了下一个进程                
                }
                flag=0;
                
            }
            if(fibonacci[target-2]<0)
            {
                if(fibonacci[target-1]==-1)//
                {
                    message T;
                    T.type=calculate;
                    T.task=target-2;
                    T.result=-1;
                    T.Dest=two;
                    T.lifetime=2;
                    write(pipe_out,&T,sizeof(message));//让下一个的下一个进程计算F【n-2】
                    fibonacci[target-2]=-2;//-2表示这个任务未完成但任务已经交给了下一个进程
                }
                
                flag=0;
            }
            if(flag==1)//前两项已知
            {
                fibonacci[target]=fibonacci[target-1]+fibonacci[target-2];
                message T;
                T.type=deliver;
                T.task=target;
                T.result=fibonacci[target];
                T.Dest=all;  
                T.lifetime=3;
                write(pipe_out,&T,sizeof(message));     //通告所有进程这个计算结果
                if(target==goal)killAll(pipe_out);
                tasks.erase(tasks.begin()+i);          
            } 
            //前两项未知       
        }
    } 
    return 0;        
}

void *childwork(void *argv)
{
    threadFargs args=*(threadFargs*)(argv);
    while (true)
    {
        sem_wait(&args.sem);
        F(args.pipe_out);
    }
}

void child_process(int my_rank, int pipe_in, int pipe_out) {
    message m;
    pthread_t mythreadid;
    sem_t sem;
    sem_init(&sem, 0, 0); 
    threadFargs mythreadFargs{pipe_out,sem};
    pthread_create(&mythreadid,0,childwork,&mythreadFargs);//创建一个用于计算fibonacci数组的线程
    pthread_detach(mythreadid);
    while (1) {
        // 读取任务
        if (read(pipe_in, &m, sizeof(message)) <0) {
            break;
        }
        m.lifetime-=1;//到了一站lifetime减少1
        if (m.type==calculate&&m.lifetime==0) 
        {
            tasks.push_back(m.task);
            sem_post(&sem);//有计算任务，唤醒计算线程
            continue;
        }
        if(m.type==deliver)
        {
            fibonacci[m.task]=m.result;
            sem_post(&sem);//数组更新了,唤醒计算线程  
            if(m.lifetime>0)write(pipe_out,&m,sizeof(message)); 
            continue;
        }
        if(m.type==godeath)
        {
            write(pipe_out,&m,sizeof(message)); 
            exit(EXIT_SUCCESS);
        }      
    }
}
// 创建管道并启动子进程
void start_children() {
    int pipe_fds[6]; // 3个管道，每个管道需要2个文件描述符
    pid_t pid[3];   // 存储子进程的PID
   
    // 初始化斐波那契数组的前两个数
    fibonacci[0] = 0;
    fibonacci[1] = 1;
    memset(fibonacci + 2, -1, sizeof(int) * (MAX_FIB - 2));

    // 创建管道
    for (int i = 0; i < 3; i++) {
        if (pipe(pipe_fds + 2 * i) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }
    }

    // 创建子进程
    for (int i = 0; i < 3; i++) {
        pid[i] = fork();
        if (pid[i] == -1) {
            perror("fork");
            exit(EXIT_FAILURE);
        }
        if (pid[i] == 0) { // 子进程          
            child_process(i, pipe_fds[(2 * i )%6], pipe_fds[(2 * (i+1) + 1)%6]);
            exit(EXIT_SUCCESS); // 子进程执行完毕后退出
        }
    }

     //初始化任务信息
    message m;
    m.type=calculate;
    m.task=goal;
    m.result=-1;
    m.Dest=one;
    m.lifetime=1;
    // 父进程向第一个子进程的管道写入任务
    write(pipe_fds[1], &m, sizeof(message));

    // 等待所有子进程结束
    for (int i = 0; i < 3; i++) {
        wait(NULL);
    }

    // 父进程关闭所有管道
    for (int i = 0; i < 6; i++) {
        close(pipe_fds[i]);
    }
    exit(EXIT_SUCCESS);
}



int main() {
    start_children();
    return 0;
}