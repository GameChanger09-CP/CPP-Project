#include "helperFunctions.h"

using namespace std;

int errorcheck(int i, const char * message){
    if (i == -1){
        cerr << "Error Encountered: " << message << " | Errno: " << errno << endl;
        _exit(1);
    }
    return i;
}

void safe_print(const string& msg) {
    pthread_mutex_lock(&print_mutex);
    cout << msg << endl;
    pthread_mutex_unlock(&print_mutex);
}

int bind_port(int socketFD, short port){
    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(port);

    int opt = 1;
    setsockopt(socketFD, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    return errorcheck(bind(socketFD, (SA *) &server, sizeof(server)), "binding socket");
}

void* get_client_request(void* conFD){
    int connectFD = (intptr_t)conFD;
    int buffer_size = 4096;
    
    size_t bytes_read;
    vector<char> buff(buffer_size, '\0');
    string dirpath = "";

    // Fixed: Properly append the exact bytes read to avoid garbage data from null terminators
    while((bytes_read = read(connectFD, buff.data(), buffer_size)) > 0){
        dirpath.append(buff.data(), bytes_read); 
        if (bytes_read < buffer_size) break;
    }

    errorcheck(bytes_read, "read from socket");

    safe_print("[Comm Thread " + to_string(hash<thread::id>()(this_thread::get_id())) + 
               "]: Scanning directory: " + dirpath);

    count_files(dirpath, connectFD);

    uint32_t server_block_size = htonl(block_size);
    write(connectFD, &server_block_size, sizeof(uint32_t));

    int counter = unsatisfied_clients[connectFD];
    uint32_t count = htonl(counter);
    write(connectFD, &count, sizeof(uint32_t));

    katalog(dirpath, connectFD);

    return NULL;
}

void count_files(string dirpath, int connectFD){
    if(dirpath.back() == '\0') dirpath.pop_back();
    if(dirpath.back() != '/') dirpath += "/";

    DIR *dir;
    struct dirent *ent;
    
    if ((dir = opendir(dirpath.c_str())) != NULL) {
        while ((ent = readdir(dir)) != NULL) {
            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
            
            string pathfile = dirpath + ent->d_name;
            struct stat pathINFO;
            stat(pathfile.c_str(), &pathINFO);
            
            if(S_ISREG(pathINFO.st_mode)){
                pthread_mutex_lock(&uc_mutex);
                if(unsatisfied_clients.find(connectFD) == unsatisfied_clients.end()){
                    unsatisfied_clients.insert(make_pair(connectFD, 1));
                } else {
                    unsatisfied_clients[connectFD] += 1;
                }
                pthread_mutex_unlock(&uc_mutex);
            }
            else if(S_ISDIR(pathINFO.st_mode)){
                count_files(pathfile, connectFD);
            }
        }
        closedir(dir);
    } else {
        errorcheck(-1, "opening directory for counting");
    }
}

void katalog(string dirpath, int connectFD){
    if(dirpath.back() == '\0') dirpath.pop_back();
    if(dirpath.back() != '/') dirpath += "/";
    
    DIR *dir;
    struct dirent *ent;
    
    if ((dir = opendir(dirpath.c_str())) != NULL) {
        while ((ent = readdir(dir)) != NULL) {
            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
            
            string pathfile = dirpath + ent->d_name;
            struct stat pathINFO;
            stat(pathfile.c_str(), &pathINFO);
            
            if(S_ISREG(pathINFO.st_mode)){
                string client_and_file = to_string(connectFD) + " " + pathfile;
                
                pthread_mutex_lock(&pool_mutex);
                while(clients.size() >= queue_size) {
                    pthread_cond_wait(&full_pool, &pool_mutex);
                }
                
                safe_print("[Comm Thread]: Enqueued file: " + pathfile);

                clients.push(client_and_file);
                pthread_cond_signal(&pool_cond);                   
                pthread_mutex_unlock(&pool_mutex);
            }
            else if(S_ISDIR(pathINFO.st_mode)){
                katalog(pathfile, connectFD);
            }
        }
        closedir(dir);
    } else {
        errorcheck(-1, "opening directory for cataloging");
    }
}

void* worker_thread(void* argi){
    while(1){
        pthread_mutex_lock(&pool_mutex);
        while(clients.empty()) {
            pthread_cond_wait(&pool_cond, &pool_mutex);   
        }
            
        string clientrequest = clients.front();
        clients.pop();

        safe_print("[Worker Thread " + to_string(hash<thread::id>()(this_thread::get_id())) + 
                   "]: Processing task");
        
        pthread_cond_signal(&full_pool);
        pthread_mutex_unlock(&pool_mutex);

        handle_client_request(clientrequest);
    }
    return NULL;
}

void* handle_client_request(string client_request){
    size_t space_pos = client_request.find(' ');
    int connectFD = stoi(client_request.substr(0, space_pos));
    string file_in_question = client_request.substr(space_pos + 1);
    file_in_question += '\0'; 

    pthread_mutex_lock(&socket_mutex);
    if(socketmap.find(connectFD) == socketmap.end()){
        errorcheck(-1, "mutex for socket unavailable");
    }
    pthread_mutex_t* my_socket_mutex = socketmap[connectFD];
    pthread_mutex_unlock(&socket_mutex);

    // Lock this specific client's socket so other threads don't interrupt our write
    pthread_mutex_lock(my_socket_mutex);

    int FDR = errorcheck(open(file_in_question.c_str(), O_RDONLY), "open file");

    uint32_t name_size = htonl(file_in_question.length());
    write(connectFD, &name_size, sizeof(uint32_t));
    write(connectFD, file_in_question.c_str(), file_in_question.length());

    struct stat metadata;
    stat(file_in_question.c_str(), &metadata);
    uint32_t file_size = htonl(metadata.st_size);
    write(connectFD, &file_size, sizeof(uint32_t));

    vector<char> buff(block_size, '\0');
    size_t bytes_read;
    
    // Fixed: Loop the write call to ensure all bytes actually make it across the network
    while((bytes_read = read(FDR, buff.data(), block_size)) > 0){
        size_t total_written = 0;
        while(total_written < bytes_read) {
            ssize_t w = write(connectFD, buff.data() + total_written, bytes_read - total_written);
            if (w <= 0) errorcheck(-1, "socket write error");
            total_written += w;
        }
    }

    close(FDR);
    
    // Done writing to the socket, unlock it
    pthread_mutex_unlock(my_socket_mutex);

    // Now let's handle the cleanup if this was the last file
    pthread_mutex_lock(&uc_mutex);
    bool is_last_file = false;
    
    if(unsatisfied_clients.find(connectFD) == unsatisfied_clients.end()){
        errorcheck(-1, "map unsatisfied_clients doesn't have this key");
    }
    else if(unsatisfied_clients[connectFD] > 1){ 
        unsatisfied_clients[connectFD] -= 1;
    }
    else { 
        unsatisfied_clients.erase(connectFD);
        is_last_file = true;
    }
    pthread_mutex_unlock(&uc_mutex);

    // If we finished the client's queue, close the socket and free memory
    if (is_last_file) {
        close(connectFD);
        
        pthread_mutex_lock(&socket_mutex);
        pthread_mutex_t* mtx_to_delete = socketmap[connectFD];
        socketmap.erase(connectFD);
        pthread_mutex_unlock(&socket_mutex);
        
        pthread_mutex_destroy(mtx_to_delete);
        delete mtx_to_delete;
        
        safe_print("[Comm Thread]: Finished sending all files to client.");
    }

    return NULL;
}