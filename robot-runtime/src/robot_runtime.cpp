#include "robot_model.hpp"
#include "robot_runtime.hpp"

#include <iostream>     // cout, flush
#include <chrono>       // steady_clock, milliseconds()
#include <thread>       // this_thread::sleep_for()
#include <sys/select.h> // select(), fd_set, FD_ZERO(), FD_SET(), struct timeval
#include <unistd.h>     // STDIN_FILENO
#include <optional>     // nullopt, optional<>
#include <string>       // string


using namespace std;
using namespace chrono;
using namespace this_thread;

void run () {
    RobotModel robot(123);
    bool done = false;

    string input_buffer;
    optional<string> message;

    while (!done) {
        if (waitForInput()) {
            readInput(STDIN_FILENO, input_buffer);

            message = extractMessage(input_buffer);

            if (message.has_value()) {
                robot.handleMessage(message.value());
            }
        }
    }
}

bool waitForInput () {
    fd_set readable_file_descriptors;
    FD_ZERO(&readable_file_descriptors);
    FD_SET(STDIN_FILENO, &readable_file_descriptors);

    struct timeval timeout = {2, 0};

    int ready = select(STDIN_FILENO + 1, &readable_file_descriptors, nullptr, nullptr, &timeout);

    if (ready == -1) {
        perror("select");
        exit(EXIT_FAILURE);
    }

    return FD_ISSET(STDIN_FILENO, &readable_file_descriptors);
}

ssize_t readInput (int fd, string& buffer) {
    char temp[256];

    ssize_t bytes_read = read(fd, temp, sizeof(temp));

    if (bytes_read > 0) {
        buffer.append(temp, bytes_read);
    }

    return bytes_read;
}

optional<string> extractMessage (string& buffer) {
    size_t position;
    optional<string> message;

    position = buffer.find("\n");

    if (position != string::npos) {
        message = buffer.substr(0, position);

        buffer.erase(0, position + 1);

        return message;
    } 
    else {
        return nullopt;
    }
}