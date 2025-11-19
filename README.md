# TCP File Transfer Project

A simple client-server file transfer application using TCP sockets in C for Windows.

## Features
- Server listens on port 8081
- Client requests files from server
- Progress indicator during file transfer
- Error handling for missing files

## Files
- `server.c` - Server application that sends files
- `client.c` - Client application that receives files
- `myfile.txt` - Sample file for testing
- `testfile.txt` - Sample file for testing

## How to Compile

```bash
gcc server.c -o server.exe -lws2_32
gcc client.c -o client.exe -lws2_32
```

## How to Run

### Option 1: Using Scripts

**Terminal 1 - Start the server:**
```bash
./run_server.sh
```

**Terminal 2 - Run the client:**
```bash
./run_client.sh testfile.txt
```

### Option 2: Manual Execution

**Terminal 1 - Start the server:**
```bash
./server.exe
```

**Terminal 2 - Run the client:**
```bash
./client.exe 127.0.0.1 testfile.txt
```

## Usage

The client syntax is:
```
./client.exe <server_ip> <filename>
```

Example:
```bash
./client.exe 127.0.0.1 myfile.txt
```

The received file will be saved with the prefix `received_` (e.g., `received_myfile.txt`)

## Notes
- Port 8081 is used (changed from 8080 to avoid conflicts)
- Server must be running before starting the client
- Files must exist in the server's directory
- Works on Windows with Winsock2

