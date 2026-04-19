#ifndef HELPERFUNCTIONS_H
#define HELPERFUNCTIONS_H

#include "dataServer.h"

using namespace std;

// Error handler
int errorcheck(int i, const char * message);

// Thread-safe print utility
void safe_print(const string& msg);

// Binding function
int bind_port(int socketFD, short port);

// Worker thread function to send a file
void* handle_client_request(string client_request);

// Handles socket request
void* get_client_request(void* conFD);

// Worker thread function that awaits assignments
void* worker_thread(void* argi);

// Adds all the dirpath files recursively in the queue
void katalog(string dirpath, int connectFD);

// Similar function that adds the number of files in the map
void count_files(string dirpath, int connectFD);

#endif