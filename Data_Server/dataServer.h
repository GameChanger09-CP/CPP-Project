#ifndef DATASERVER_H
#define DATASERVER_H

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <iterator>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/wait.h>
#include <queue>
#include <thread>
#include <dirent.h>
#include <sys/ioctl.h> 
#include <sys/socket.h>
#include <pthread.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define BACKLOG 1280
#define SA struct sockaddr

using namespace std;

// Execution queue
extern queue<string> clients; 

// Map of requests for each socket
extern map<int, int> unsatisfied_clients; 

// Mutexes and Condition Variables
extern pthread_mutex_t uc_mutex;
extern pthread_mutex_t pool_mutex;
extern pthread_cond_t pool_cond;
extern pthread_cond_t full_pool;

// Thread-safe console printing
extern pthread_mutex_t print_mutex;

// Configuration variables
extern int block_size;
extern int thread_pool_size;
extern int queue_size;

// Map socket to a mutex pointer to ensure isolated writes
extern map<int, pthread_mutex_t*> socketmap;
extern pthread_mutex_t socket_mutex;

#endif