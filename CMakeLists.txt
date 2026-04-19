cmake_minimum_required(VERSION 3.10)
project(TCPSyncServer)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(server Data_Server/dataServer.cpp Data_Server/helperFunctions.cpp)
target_link_libraries(server pthread)

add_executable(client Remote_Client/remoteClient.cpp)
target_link_libraries(client pthread)