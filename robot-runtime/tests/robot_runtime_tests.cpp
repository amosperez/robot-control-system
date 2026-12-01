#include "robot_runtime.hpp"
#include "robot_model.hpp"

#include <unistd.h>     // pipe(), dup(), dup2(), read(), write(), close()
#include <cstdio>       // perror()
#include <cstdlib>      // exit(), EXIT_FAILURE
#include <cassert>      // assert()
#include <cstring>      // strcmp()
#include <string.h>     // strlen()
#include <iostream>     // cout, flush




int main() {

    // Given:   Input is available on STDIN_FILENO, and timeout is not nullptr.
    // When:    waitForInput() is called to wait for input on STDIN_FILENO.
    // Then:    waitForInput() returns true.
    {
        /* ------------- "in" pipe creation and STDIN_FILENO replacement */

        // Create the "in" pipe.
        int in[2];
        if (pipe(in) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        // Create another reference to the resource STDIN_FILENO refers to.
        int original_stdin = dup(STDIN_FILENO);
        if (original_stdin == -1) {
            perror("dup");
            exit(EXIT_FAILURE);
        }

        // Replace the resource referenced by STDIN_FILENO with the one referenced by in[0].
        if (dup2(in[0], STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        // Remove the in[0] reference. STDIN_FILENO now refers to the same resource, so in[0] is no longer needed.
        close(in[0]);

        /* ------------- */

        const char* command = "quit\n";
        if (write(in[1], command, 5) != 5) {
            perror("write");
            return EXIT_FAILURE;
        }

        assert(waitForInput() == true);

        close(in[1]);

        /* ------------- Restore STDIN_FILENO */

        // Replace the resource referenced by STDIN_FILENO with the one referenced by original_stdin.
        if (dup2(original_stdin, STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(original_stdin);
    }
    
    // Given:   Input is not available on STDIN_FILENO, and timeout is not nullptr.
    // When:    waitForInput() waits for input on STDIN_FILENO.
    // Then:    waitForInput() returns false.
    {
        /* ------------- "in" pipe creation and STDIN_FILENO replacement */

        // Create the "in" pipe.
        int in[2];
        if (pipe(in) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        // Create another reference to the resource STDIN_FILENO refers to.
        int original_stdin = dup(STDIN_FILENO);
        if (original_stdin == -1) {
            perror("dup");
            exit(EXIT_FAILURE);
        }

        // Replace the resource referenced by STDIN_FILENO with the one referenced by in[0].
        if (dup2(in[0], STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        // Remove the in[0] reference. STDIN_FILENO now refers to the same resource, so in[0] is no longer needed.
        close(in[0]);

        /* ------------- */

        assert(waitForInput() == false);

        close(in[1]);

        /* ------------- Restore STDIN_FILENO */

        // Replace the resource referenced by STDIN_FILENO with the one referenced by original_stdin.
        if (dup2(original_stdin, STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(original_stdin);
    }

    // Given:   Input is available on STDIN_FILENO with 12 bytes of data. 
    // When:    readInput() is called with STDIN_FILENO and input_buffer.
    // Then:    readInput() returns 12.
    {
        int in[2];
        if (pipe(in) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        int original_stdin = dup(STDIN_FILENO);
        if (original_stdin == -1) {
            perror("dup");
            exit(EXIT_FAILURE);
        }

        if (dup2(in[0], STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(in[0]);

        string input_buffer;
        ssize_t bytes_read;

        const char* message = "hello\nagain\n";
        ssize_t message_length = strlen(message);

        if (write(in[1], message, message_length) != message_length) {
            perror("write");
            exit(EXIT_FAILURE);
        }

        close(in[1]);

        bytes_read = readInput(STDIN_FILENO, input_buffer);

        assert(bytes_read >= 0 && static_cast<size_t>(bytes_read) == strlen(message));

        if (dup2(original_stdin, STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(original_stdin);

    }

    // Given:   input_buffer contains "hello\nworld\n".
    // When:    extractMessage() is called for the first time with input_buffer.
    // Then:    extractMessage() returns "hello\n"
    //
    // When:    extractMessage() is called for the second time with input_buffer.
    // Then:    extractMessage() returns "world\n"
    {
        int in[2];
        if (pipe(in) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        int original_stdin = dup(STDIN_FILENO);
        if (original_stdin == -1) {
            perror("dup");
            exit(EXIT_FAILURE);
        }

        if (dup2(in[0], STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(in[0]);

        string input_buffer;
        ssize_t bytes_read;
        const char* incoming_message = "hello\nworld\n";
        ssize_t incoming_message_length = strlen(incoming_message);

        if (write(in[1], incoming_message, incoming_message_length) != incoming_message_length) {
            perror("write");
            exit(EXIT_FAILURE);
        }

        close(in[1]);

        bytes_read = readInput(STDIN_FILENO, input_buffer);

        assert(bytes_read >= 0 && bytes_read == incoming_message_length);

        auto extracted_message = extractMessage(input_buffer);

        assert(extracted_message.has_value());

        assert(extracted_message.value().compare("hello") == 0);

        extracted_message = extractMessage(input_buffer);

        assert(extracted_message.has_value());

        assert(extracted_message.value().compare("world") == 0);

        if (dup2(original_stdin, STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(original_stdin);
    }




    // Given:   extractMessage() returns "moved".
    // When:    robot.handleMessage() is called with, or receives, "move".
    // Then:    robot.getState() returns RobotState::Runnning.
    {    
        RobotModel robot(123);

        int in[2];
        if (pipe(in) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        int original_stdin = dup(STDIN_FILENO);
        if (original_stdin == -1) {
            perror("dup");
            exit(EXIT_FAILURE);
        }

        if (dup2(in[0], STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }
        close(in[0]);

        string input_buffer;
        ssize_t bytes_read;
        const char* incoming_message = "move\n";
        ssize_t incoming_message_length = strlen(incoming_message);

        if (write(in[1], incoming_message, incoming_message_length) != incoming_message_length) {
            perror("write");
            exit(EXIT_FAILURE);
        }

        close(in[1]);

        bytes_read = readInput(STDIN_FILENO, input_buffer);

        assert(bytes_read >= 0 && bytes_read == incoming_message_length);

        auto extracted_message = extractMessage(input_buffer);

        assert(extracted_message.has_value());

        assert(extracted_message.value().compare("move") == 0);

        robot.handleMessage(extracted_message.value());

        assert(robot.getState() == RobotState::Running);

        if (dup2(original_stdin, STDIN_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        close(original_stdin);
    }
}