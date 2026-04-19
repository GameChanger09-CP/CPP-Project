CXX = g++
CXXFLAGS = -std=c++14 -pthread -Wall -Wextra -O2

all: server client

server: Data_Server/helperFunctions.o Data_Server/dataServer.o
	$(CXX) $(CXXFLAGS) -o Data_Server/dataServer Data_Server/dataServer.o Data_Server/helperFunctions.o

client: Remote_Client/remoteClient.o
	$(CXX) $(CXXFLAGS) -o Remote_Client/remoteClient Remote_Client/remoteClient.o

Remote_Client/remoteClient.o: Remote_Client/remoteClient.cpp Remote_Client/remoteClient.h
	$(CXX) $(CXXFLAGS) -c Remote_Client/remoteClient.cpp -o Remote_Client/remoteClient.o

Data_Server/helperFunctions.o: Data_Server/helperFunctions.cpp Data_Server/helperFunctions.h Data_Server/dataServer.h
	$(CXX) $(CXXFLAGS) -c Data_Server/helperFunctions.cpp -o Data_Server/helperFunctions.o

Data_Server/dataServer.o: Data_Server/dataServer.cpp Data_Server/dataServer.h Data_Server/helperFunctions.h
	$(CXX) $(CXXFLAGS) -c Data_Server/dataServer.cpp -o Data_Server/dataServer.o

clean:
	rm -f Remote_Client/remoteClient Data_Server/dataServer Remote_Client/*.o Data_Server/*.o