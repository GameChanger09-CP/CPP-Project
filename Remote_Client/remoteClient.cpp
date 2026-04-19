#include "remoteClient.h"

using namespace std;

int main(int argc, char *argv[]){

    int port, sockFD;     
    struct hostent *server_ip;
    char *directory = nullptr;

    if (argc != 7){
        cerr << "Usage: ./remoteClient -i <server_ip> -p <server_port> -d <directory>\n";
        exit(1);
    }
    
    int cc;
    while ((cc = getopt(argc, argv, "i:p:d:")) != -1){
        switch(cc){
            case 'i':
                if ((server_ip = gethostbyname(optarg)) == NULL){
                    herror("gethostbyname");
                    exit(1);
                }
                break;
            case 'p': port = atoi(optarg); break;
            case 'd': directory = optarg; break;
            default:
                cerr << "Usage: ./remoteClient -i <server_ip> -p <server_port> -d <directory>\n";
                exit(1);
        }
    }

    cout << "\n[Client Configuration]\n";
    cout << "Server IP: " << server_ip->h_name << "\n";
    cout << "Port: " << port << "\n";
    cout << "Directory: " << directory << "\n\n";

    struct sockaddr_in server;
    errorcheck(sockFD = socket(AF_INET, SOCK_STREAM, 0), "socket");

    server.sin_family = AF_INET;
    memcpy(&server.sin_addr, server_ip->h_addr, server_ip->h_length);
    server.sin_port = htons(port);

    errorcheck(connect(sockFD, (SA *) &server, sizeof(server)), "connect");
    cout << "Established Connection to: " << inet_ntoa(server.sin_addr) << " on port: " << port << "\n\n";
    
    string folder(directory);
    folder += '\0';
    errorcheck(write(sockFD, folder.c_str(), folder.length()), "write path");

    size_t bytes_read = 0;
    uint32_t server_block_size;
    bytes_read = read(sockFD, &server_block_size, sizeof(uint32_t));
    if(bytes_read != sizeof(uint32_t)) errorcheck(-1, "read block size");

    uint32_t block_size = ntohl(server_block_size);

    uint32_t folder_file_count;
    bytes_read = read(sockFD, &folder_file_count, sizeof(uint32_t));
    if(bytes_read != sizeof(uint32_t)) errorcheck(-1, "read file count");
    uint32_t file_count = ntohl(folder_file_count);

    vector<char> buff(block_size, '\0');

    for(uint32_t i = 0; i < file_count; i++){
        uint32_t name_size;
        bytes_read = read(sockFD, &name_size, sizeof(uint32_t));
        if(bytes_read != sizeof(uint32_t)) errorcheck(-1, "read name size");
        
        uint32_t filepath_size = ntohl(name_size);

        vector<char> path_buff(filepath_size + 1, '\0');
        bytes_read = read(sockFD, path_buff.data(), filepath_size);
        if(bytes_read != filepath_size) errorcheck(-1, "read path name");

        string filename(path_buff.data());

        // Safe directory string copy for dirname to recreate folder structures
        char* dir_copy = strdup(filename.c_str());
        char* dir_path = dirname(dir_copy);
        
        struct stat dirStat;
        if(!(stat(dir_path, &dirStat) == 0 && S_ISDIR(dirStat.st_mode))){
            string cmd = "mkdir -p " + string(dir_path);
            system(cmd.c_str());
        }
        free(dir_copy);

        struct stat fileStat;
        if(stat(filename.c_str(), &fileStat) == 0 && S_ISREG(fileStat.st_mode)){
            string cmd = "rm " + filename;
            system(cmd.c_str());
        }

        int fd = errorcheck(open(filename.c_str(), O_WRONLY | O_CREAT, 0644), "open file");

        uint32_t file_sizeH;
        bytes_read = read(sockFD, &file_sizeH, sizeof(uint32_t));
        if(bytes_read != sizeof(uint32_t)) errorcheck(-1, "read file size");
        size_t file_size = ntohl(file_sizeH);
        
        fill(buff.begin(), buff.end(), '\0');
        
        while(file_size != 0){
            size_t to_read = (file_size > block_size) ? block_size : file_size;
            
            bytes_read = read(sockFD, buff.data(), to_read);
            if(bytes_read != to_read) errorcheck(-1, "read file payload");
            
            file_size -= bytes_read;

            int dd = write(fd, buff.data(), bytes_read);
            if (dd != bytes_read) errorcheck(-1, "write to file");

            fill(buff.begin(), buff.end(), '\0');
        }
        
        close(fd);
        cout << "[Success] Received: " << filename << "\n";
    }
    
    close(sockFD);
    return 0;
}

int errorcheck(int i, const char * message){
    if (i == -1){
        cerr << "Error Encountered: " << message << " | Errno: " << errno << endl;
        _exit(1);
    }
    return i;
}