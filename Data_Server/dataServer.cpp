#include "dataServer.h"
#include "helperFunctions.h"

using namespace std;

// Globals
queue<string> clients;
pthread_mutex_t pool_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t pool_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t full_pool = PTHREAD_COND_INITIALIZER;

map<int, int> unsatisfied_clients; 
pthread_mutex_t uc_mutex = PTHREAD_MUTEX_INITIALIZER;

// Fixed: Storing pointers to mutexes to avoid copy-constructor issues
map<int, pthread_mutex_t*> socketmap;
pthread_mutex_t socket_mutex = PTHREAD_MUTEX_INITIALIZER;

// Thread-safe console printing mutex
pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;

int thread_pool_size;
int queue_size;
int block_size;
int PORT;

int main(int argc, char **argv){

    if (argc != 9){
        cerr << "Usage: ./dataServer -p <port> -s <thread_pool_size> -q <queue_size> -b <block_size>\n";
        exit(1);
    }
    
    int cc;
    while ((cc = getopt(argc, argv, "p:s:q:b:")) != -1){
        switch(cc){
            case 'p': PORT = atoi(optarg); break;
            case 's': thread_pool_size = atoi(optarg); break;
            case 'q': queue_size = atoi(optarg); break;
            case 'b': block_size = atoi(optarg); break;
            default:
                cerr << "Usage: ./dataServer -p <port> -s <thread_pool_size> -q <queue_size> -b <block_size>\n";
                exit(1);
        }
    }

    cout << "\n[Server Configuration]\n";
    cout << "Port: " << PORT << "\n";
    cout << "Thread Pool Size: " << thread_pool_size << "\n";
    cout << "Queue Size: " << queue_size << "\n";
    cout << "Block Size: " << block_size << "\n\n";

    // Initialize thread pool 
    vector<pthread_t> thread_pool(thread_pool_size);
    for(int i = 0; i < thread_pool_size; i++){
        pthread_create(&thread_pool[i], NULL, worker_thread, NULL);
    }

    // AF_INET: IPv4, SOCK_STREAM: TCP
    int socketFD = errorcheck(socket(AF_INET, SOCK_STREAM, 0), "creating socket");

    bind_port(socketFD, PORT);
    cout << "Server successfully initialized.\n";
    
    errorcheck(listen(socketFD, BACKLOG), "listen");
    cout << "Listening for connections on port " << PORT << "...\n\n";

    while(1){
        struct sockaddr_in addr;
        socklen_t addr_len = sizeof(addr);
        int connectFD;
        
        errorcheck(connectFD = accept(socketFD, (SA*) &addr, &addr_len), "accept connection");            
        
        pthread_mutex_lock(&print_mutex);
        cout << "[Network] Accepted connection from " << inet_ntoa(addr.sin_addr) << "\n";
        pthread_mutex_unlock(&print_mutex);

        // Safe integer casting to pass into the thread
        intptr_t clientSocket = connectFD;

        // Fixed: Dynamically allocate the mutex so we can store it in the map safely
        pthread_mutex_lock(&socket_mutex);
        if(socketmap.find(connectFD) == socketmap.end()){
            pthread_mutex_t* new_socket_mutex = new pthread_mutex_t;
            pthread_mutex_init(new_socket_mutex, NULL);
            socketmap[connectFD] = new_socket_mutex;
        }
        pthread_mutex_unlock(&socket_mutex);

        pthread_t com_thread;
        pthread_create(&com_thread, NULL, get_client_request, (void*)clientSocket);
        pthread_detach(com_thread);
    }
    
    return 0; 
}