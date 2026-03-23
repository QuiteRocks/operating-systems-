// This program is made by Zahra Alsulaimawi.
// The program processes input text using 4 threads.
// - Input Thread reads lines from standard input.
// - Line Separator Thread replaces line separators with spaces.
// - Plus Sign Thread replaces '++' with '^'.
// - Output Thread writes the processed data as lines of 80 characters.
// Credits: w3schools and geeksforgeek

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h> //creat and mangers threads in program
#include <string.h>
#include <stdbool.h> //provid a bool type as well as true or false

#define BUFFER_SIZE 50000
#define LINE_LENGTH 80

char buffer_1[BUFFER_SIZE], buffer_2[BUFFER_SIZE], buffer_3[BUFFER_SIZE]; //buffers for data sharing between threads
int count_1 = 0, count_2 = 0, count_3 = 0;

pthread_mutex_t mutex_1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_2 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_3 = PTHREAD_MUTEX_INITIALIZER;

pthread_cond_t full_1 = PTHREAD_COND_INITIALIZER;
pthread_cond_t full_2 = PTHREAD_COND_INITIALIZER;
pthread_cond_t full_3 = PTHREAD_COND_INITIALIZER;

bool stop = false; // Flag to sign when to stop processing

void* input_thread(void* args) {// reads input lines from users input
    char line[1001];
    while (fgets(line, sizeof(line), stdin)) {
        if (strcmp(line, "STOP\n") == 0) { //check for stop command
            stop = true;
            pthread_cond_signal(&full_1); // signal to allow other threads to finsh
            break;
        }
        pthread_mutex_lock(&mutex_1); // lock the buffer 
        size_t len = strlen(line);
        memcpy(&buffer_1[count_1], line, len); // copy input line to buffer 1 without null terminator
        count_1 += len; // update count of characters in buffer 1
        pthread_cond_signal(&full_1); // signal that buffer 1 has data
        pthread_mutex_unlock(&mutex_1); // unlock the buffer
    }

    if (!stop) {
        stop = true;
        pthread_cond_signal(&full_1);
    }
    return NULL;
}


void* line_separator_thread(void* args) { //replaces a new line character with spaces 
    while (1) {
        pthread_mutex_lock(&mutex_1);
        while (count_1 == 0 && !stop) pthread_cond_wait(&full_1, &mutex_1); //wait until buffer 1 has data or stop inputed
        if (stop && count_1 == 0) { pthread_mutex_unlock(&mutex_1); break; }

        pthread_mutex_lock(&mutex_2);
        for (int i = 0; i < count_1; i++) buffer_2[count_2++] = (buffer_1[i] == '\n') ? ' ' : buffer_1[i]; //replace new line charachters with space adn sopy buffer 2
        count_1 = 0; // reset count 1 after processing
        pthread_cond_signal(&full_2); // signal that buffer 2 has data
        pthread_mutex_unlock(&mutex_2);
        pthread_mutex_unlock(&mutex_1);
    }
    return NULL;
}


void* plus_sign_thread(void* args) { // replaces '++' with '^'
    while (1) {
        pthread_mutex_lock(&mutex_2);
        while (count_2 == 0 && !stop) pthread_cond_wait(&full_2, &mutex_2); //wait until buffer 2 has data or stop is inputed
        if (stop && count_2 == 0) { pthread_mutex_unlock(&mutex_2); break; }

        pthread_mutex_lock(&mutex_3);
        int i = 0;
        while (i < count_2) {  // replace '++' with '^' and copy to buffer 3
            if (buffer_2[i] == '+' && i + 1 < count_2 && buffer_2[i + 1] == '+') { 
                buffer_3[count_3++] = '^'; 
                i += 2;
            } else {
                buffer_3[count_3++] = buffer_2[i++];
            }
        }
        count_2 = 0; // rest count 2 after procssing
        pthread_cond_signal(&full_3); // signal that buffer 3 has data
        pthread_mutex_unlock(&mutex_3);
        pthread_mutex_unlock(&mutex_2);
    }
    return NULL;
}

void* output_thread(void* args) { // writes processed data as lines of 80 characters
    printf("\n");
    fflush(stdout);

    while (1) {
        pthread_mutex_lock(&mutex_3);
        while (count_3 < LINE_LENGTH && !stop) pthread_cond_wait(&full_3, &mutex_3); // Wait until buffer 3 has enough data for a full line or stop inputed
        if (stop && count_3 == 0) { pthread_mutex_unlock(&mutex_3); break; }

        while (count_3 >= LINE_LENGTH) { // write complete lines of 80 characters to standard output
            fwrite(buffer_3, sizeof(char), LINE_LENGTH, stdout);
            fputc('\n', stdout); // add newline after each 80 character line
            fflush(stdout);
            memmove(buffer_3, buffer_3 + LINE_LENGTH, count_3 - LINE_LENGTH); // shift remaining data to the beginning
            count_3 -= LINE_LENGTH; // update count 3
        }
        pthread_mutex_unlock(&mutex_3);
    }
    return NULL;
}

int main() {
    pthread_t threads[4];
    pthread_create(&threads[0], NULL, input_thread, NULL);  // ceate threads for input, line separator, plus sign replacement, and output
    pthread_create(&threads[1], NULL, line_separator_thread, NULL);
    pthread_create(&threads[2], NULL, plus_sign_thread, NULL);
    pthread_create(&threads[3], NULL, output_thread, NULL);
    for (int i = 0; i < 4; i++) pthread_join(threads[i], NULL); // wait for all threads to finsh
    return 0;
}